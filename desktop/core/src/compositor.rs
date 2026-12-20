//! Experimental opaque software compositor for a persistent offscreen surface.
//! Trusted in-process caller only: no IPC, client authentication, hardware or GPU.
use alloc::{collections::BTreeMap, vec::Vec};
use crate::{geometry::{Point,Rect}, raster::{Surface,MAX_DIMENSION}, shell::WindowId,
    workspace::{Scene,Window}, input::{Event,MouseButton,Shortcut,shortcut}};

pub const MAX_CLIENT_BYTES: usize = 64 * 1024 * 1024;
#[derive(Clone,Copy,Debug,Eq,PartialEq)]
pub enum Error { Dimensions, Buffer, Budget, Target, Scene(crate::workspace::Error) }
impl From<crate::workspace::Error> for Error {
    fn from(e:crate::workspace::Error)->Self { Self::Scene(e) }
}
#[derive(Clone,Copy,Debug,Eq,PartialEq)]
pub enum Dispatch { Shell(Shortcut), Window { id:WindowId,event:Event } }
pub struct Compositor {
    screen: Rect,
    scene: Scene,
    buffers: BTreeMap<u64,Vec<u32>>,
    bytes: usize,
    background: u32,
    damage: Option<Rect>,
    capture: Option<WindowId>,
}
fn union(a:Rect,b:Rect)->Rect {
    let x=a.x().min(b.x()); let y=a.y().min(b.y());
    let right=a.right().max(b.right()); let bottom=a.bottom().max(b.bottom());
    // All inputs have already been clipped to the same validated screen.
    Rect::new(x,y,(i64::from(right)-i64::from(x)) as u32,
        (i64::from(bottom)-i64::from(y)) as u32).expect("bounded damage")
}
fn validate_pixels(bounds:Rect,pixels:&Vec<u32>)->Result<usize,Error> {
    let w=bounds.width() as usize; let h=bounds.height() as usize;
    if w>MAX_DIMENSION || h>MAX_DIMENSION {return Err(Error::Dimensions)}
    if w.checked_mul(h)!=Some(pixels.len()) {return Err(Error::Buffer)}
    pixels.capacity().checked_mul(core::mem::size_of::<u32>()).ok_or(Error::Budget)
}
impl Compositor {
    pub fn new(width:u32,height:u32,workspaces:u8,background:u32)->Result<Self,Error> {
        if width as usize>MAX_DIMENSION || height as usize>MAX_DIMENSION {return Err(Error::Dimensions)}
        let screen=Rect::new(0,0,width,height).ok_or(Error::Dimensions)?;
        Ok(Self{screen,scene:Scene::new(workspaces)?,buffers:BTreeMap::new(),
            bytes:0,background,damage:Some(screen),capture:None})
    }
    pub fn scene(&self)->&Scene{&self.scene}
    pub fn client_bytes(&self)->usize{self.bytes}
    pub fn damage(&self)->Option<Rect>{self.damage}
    pub fn invalidate_all(&mut self){self.damage=Some(self.screen);}
    fn invalidate(&mut self,r:Rect){
        if let Some(r)=self.screen.intersection(r){
            self.damage=Some(self.damage.map_or(r,|old|union(old,r)));
        }
    }
    fn visible(&self,w:Window)->bool{w.workspace==self.scene.active()&&!w.minimized}
    fn window(&self,id:WindowId)->Result<Window,Error>{
        self.scene.window(id).copied().ok_or(Error::Scene(crate::workspace::Error::Unknown))
    }
    fn budget(&self,old:usize,new:usize)->Result<usize,Error>{
        let total=self.bytes.checked_sub(old).and_then(|n|n.checked_add(new)).ok_or(Error::Budget)?;
        if total>MAX_CLIENT_BYTES{return Err(Error::Budget)}
        Ok(total)
    }
    pub fn add(&mut self,w:Window,pixels:Vec<u32>)->Result<(),Error>{
        let total=self.budget(0,validate_pixels(w.bounds,&pixels)?)?;
        self.scene.add(w)?;
        self.buffers.insert(w.id.0,pixels);
        self.bytes=total;
        if self.visible(w){self.invalidate(w.bounds);}
        Ok(())
    }
    /// Full replacement of a client's pixels, possibly resizing it; no stale partial buffers.
    pub fn replace(&mut self,id:WindowId,bounds:Rect,pixels:Vec<u32>)->Result<(),Error>{
        let old=self.window(id)?;
        let capacity=self.buffers.get(&id.0).ok_or(Error::Buffer)?.capacity()*core::mem::size_of::<u32>();
        let total=self.budget(capacity,validate_pixels(bounds,&pixels)?)?;
        self.scene.set_bounds(id,bounds)?;
        self.buffers.insert(id.0,pixels);
        self.bytes=total;
        if self.visible(old){self.invalidate(old.bounds);self.invalidate(bounds);}
        Ok(())
    }
    pub fn move_window(&mut self,id:WindowId,x:i32,y:i32)->Result<(),Error>{
        let old=self.window(id)?;
        let bounds=Rect::new(x,y,old.bounds.width(),old.bounds.height()).ok_or(Error::Dimensions)?;
        self.scene.set_bounds(id,bounds)?;
        if self.visible(old){self.invalidate(old.bounds);self.invalidate(bounds);}
        Ok(())
    }
    pub fn close(&mut self,id:WindowId)->Result<(),Error>{
        let old=self.window(id)?;
        self.scene.close(id)?;
        let p=self.buffers.remove(&id.0).expect("scene buffer invariant");
        self.bytes-=p.capacity()*core::mem::size_of::<u32>();
        if self.capture==Some(id){self.capture=None;}
        if self.visible(old){self.invalidate(old.bounds);}
        Ok(())
    }
    pub fn minimize(&mut self,id:WindowId)->Result<(),Error>{
        let old=self.window(id)?;
        self.scene.minimize(id)?;
        if self.capture==Some(id){self.capture=None;}
        if self.visible(old){self.invalidate(old.bounds);}
        Ok(())
    }
    pub fn raise(&mut self,id:WindowId)->Result<(),Error>{
        let old=self.window(id)?;
        self.scene.raise(id)?;
        self.invalidate(old.bounds);
        Ok(())
    }
    pub fn switch(&mut self,workspace:u8)->Result<(),Error>{
        let before=self.scene.active();
        self.scene.switch(workspace)?;
        if before!=workspace{self.capture=None;self.invalidate_all();}
        Ok(())
    }
    /// Render into the same persistent target each time. Call invalidate_all when replacing it.
    /// The single bounding damage rectangle may include unchanged areas.
    pub fn render(&mut self,surface:&mut Surface<'_>)->Result<Option<Rect>,Error>{
        if surface.bounds()!=self.screen{return Err(Error::Target)}
        let Some(clip)=self.damage else{return Ok(None)};
        surface.fill(clip,self.background);
        for w in self.scene.visible(){
            if w.bounds.intersection(clip).is_none(){continue}
            let pixels=self.buffers.get(&w.id.0).ok_or(Error::Buffer)?;
            surface.blit_clipped(w.bounds,pixels,clip).map_err(|_|Error::Buffer)?;
        }
        self.damage=None;
        Ok(Some(clip))
    }
    /// Route normalized events. Mouse coordinates remain in screen space.
    /// The caller must deliver focus/capture cancellation on external state changes.
    /// Only left-button capture is modeled; this is not a complete input protocol.
    pub fn route(&mut self,event:Event)->Option<Dispatch>{
        if let Some(s)=shortcut(event){return Some(Dispatch::Shell(s))}
        let id=match event{
            Event::Button{at,button:MouseButton::Left,down:true}=>{
                let id=self.capture.or_else(||self.scene.hit(at))?;
                self.raise(id).ok()?;
                self.capture=Some(id);id
            }
            Event::Button{at,button:MouseButton::Left,down:false}=>{
                self.capture.take().or_else(||self.scene.hit(at))?
            }
            Event::Move(at)=>self.capture.or_else(||self.scene.hit(at))?,
            Event::Button{at,..}|Event::Scroll{at,..}=>self.scene.hit(at)?,
            Event::FocusLost=>self.capture.take().or_else(||self.scene.focused())?,
            Event::Key{..}|Event::Text(_)=>self.scene.focused()?,
        };
        Some(Dispatch::Window{id,event})
    }
}
#[cfg(test)]
mod tests{
    use super::*;
    use alloc::vec;
    fn window(id:u64,x:i32,y:i32,w:u32,h:u32,workspace:u8)->Window{
        Window{id:WindowId(id),bounds:Rect::new(x,y,w,h).unwrap(),workspace,minimized:false}
    }
    #[test]
    fn overlap_move_and_damage_restore_background(){
        let mut c=Compositor::new(8,4,1,9).unwrap();
        c.add(window(1,0,0,3,3,0),vec![1;9]).unwrap();
        c.add(window(2,1,1,2,2,0),vec![2;4]).unwrap();
        let mut p=[0;32];let mut s=Surface::new(&mut p,8,4,8).unwrap();
        assert_eq!(c.render(&mut s),Ok(Some(s.bounds())));
        assert_eq!(s.pixel(Point{x:1,y:1}),Some(2));
        assert_eq!(c.render(&mut s),Ok(None));
        c.move_window(WindowId(2),5,1).unwrap();
        assert_eq!(c.damage(),Rect::new(1,1,6,2));
        c.render(&mut s).unwrap();
        assert_eq!(s.pixel(Point{x:1,y:1}),Some(1));
        assert_eq!(s.pixel(Point{x:5,y:1}),Some(2));
        assert_eq!(s.pixel(Point{x:7,y:3}),Some(9));
    }
    #[test]
    fn invalid_resize_does_not_mutate_scene_or_budget(){
        let mut c=Compositor::new(4,4,1,0).unwrap();
        let w=window(1,0,0,2,2,0);c.add(w,vec![1;4]).unwrap();
        let bytes=c.client_bytes();
        assert_eq!(c.replace(w.id,Rect::new(0,0,3,3).unwrap(),vec![2;4]),Err(Error::Buffer));
        assert_eq!(c.scene().window(w.id),Some(&w));
        assert_eq!(c.client_bytes(),bytes);
        c.replace(w.id,Rect::new(0,0,1,1).unwrap(),vec![3]).unwrap();
        c.close(w.id).unwrap();assert_eq!(c.client_bytes(),0);
    }
    #[test]
    fn workspace_switch_and_minimize_repaint(){
        let mut c=Compositor::new(2,2,2,7).unwrap();
        c.add(window(1,0,0,2,2,0),vec![1;4]).unwrap();
        c.add(window(2,0,0,2,2,1),vec![2;4]).unwrap();
        let mut p=[0;4];let mut s=Surface::new(&mut p,2,2,2).unwrap();
        c.render(&mut s).unwrap();assert_eq!(s.pixel(Point{x:0,y:0}),Some(1));
        c.switch(1).unwrap();c.render(&mut s).unwrap();assert_eq!(s.pixel(Point{x:0,y:0}),Some(2));
        c.minimize(WindowId(2)).unwrap();c.render(&mut s).unwrap();assert_eq!(s.pixel(Point{x:0,y:0}),Some(7));
        c.raise(WindowId(2)).unwrap();c.render(&mut s).unwrap();assert_eq!(s.pixel(Point{x:0,y:0}),Some(2));
    }
    #[test]
    fn left_capture_routes_release_outside(){
        let mut c=Compositor::new(8,8,1,0).unwrap();
        c.add(window(1,0,0,2,2,0),vec![1;4]).unwrap();
        c.add(window(2,3,0,2,2,0),vec![2;4]).unwrap();
        let press=Event::Button{at:Point{x:0,y:0},button:MouseButton::Left,down:true};
        assert_eq!(c.route(press),Some(Dispatch::Window{id:WindowId(1),event:press}));
        let release=Event::Button{at:Point{x:3,y:0},button:MouseButton::Left,down:false};
        assert_eq!(c.route(release),Some(Dispatch::Window{id:WindowId(1),event:release}));
        let move_event=Event::Move(Point{x:3,y:0});
        assert_eq!(c.route(move_event),Some(Dispatch::Window{id:WindowId(2),event:move_event}));
    }
    #[test]
    fn rejects_wrong_target_without_losing_damage(){
        let mut c=Compositor::new(2,2,1,0).unwrap();
        let mut p=[0;1];let mut s=Surface::new(&mut p,1,1,1).unwrap();
        assert_eq!(c.render(&mut s),Err(Error::Target));
        assert_eq!(c.damage(),Rect::new(0,0,2,2));
    }
    #[test]
    fn damage_does_not_touch_unaffected_pixels(){
        let mut c=Compositor::new(4,4,1,9).unwrap();
        let mut p=[0;16];let mut s=Surface::new(&mut p,4,4,4).unwrap();
        c.add(window(1,0,0,4,4,0),vec![1;16]).unwrap();
        c.render(&mut s).unwrap();
        s.fill(Rect::new(3,3,1,1).unwrap(),77);
        c.add(window(2,0,0,1,1,0),vec![2]).unwrap();
        c.render(&mut s).unwrap();
        assert_eq!(s.pixel(Point{x:0,y:0}),Some(2));
        assert_eq!(s.pixel(Point{x:3,y:3}),Some(77));
    }
}
