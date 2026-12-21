//! Offscreen application panels. Rendering and hit regions share the same layout.
//! All inputs are local snapshots; actions are intents, never OS operations.
use alloc::{format, vec::Vec};
use crate::{
    explorer::{Directory, EntryId, Kind, Sort as FileSort},
    processes::{ProcessKey, TaskManager, Sort as ProcessSort},
    launcher::Catalog, shell::{Taskbar, WindowId}, file_search::{Candidate, rank},
    geometry::{Point, Rect}, raster::Surface, icons::{self, Icon},
    theme::Design, typography,
};

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Intent<'a> {
    File(EntryId), Process(ProcessKey), Launch(&'a str), SearchResult(&'a str),
    Start, Search, Focus(WindowId),
}
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct Hit<'a> { pub bounds: Rect, pub intent: Intent<'a> }
#[derive(Default)]
pub struct Frame<'a> { hits: Vec<Hit<'a>> }
impl<'a> Frame<'a> {
    pub fn hit(&self, at: Point) -> Option<Intent<'a>> {
        self.hits.iter().rev().find(|h|h.bounds.contains(at)).map(|h|h.intent)
    }
    pub fn regions(&self) -> &[Hit<'a>] { &self.hits }
    fn add(&mut self, bounds: Rect, intent: Intent<'a>) {
        self.hits.push(Hit { bounds, intent });
    }
}
/// Visible panels are clipped to the surface, avoiding unbounded coordinates.
fn panel(surface: &mut Surface<'_>, bounds: Rect, design: &Design) -> Option<Rect> {
    let r = surface.bounds().intersection(bounds)?;
    surface.fill(r, design.colors.panel);
    Some(r)
}
fn section(r: Rect, x: u32, y: u32, w: u32, h: u32) -> Option<Rect> {
    if x >= r.width() || y >= r.height() { return None; }
    Rect::new(r.x() + x as i32, r.y() + y as i32,
        w.min(r.width()-x), h.min(r.height()-y))
}
fn scale(d: &Design) -> u8 { (d.metrics.icon_size / 12).clamp(1,4) as u8 }
fn label(surface: &mut Surface<'_>, r: Rect, text: &str, d: &Design, color: u32) {
    let s = scale(d);
    let height = typography::GLYPH_HEIGHT * u32::from(s);
    if r.height() < height { return; }
    let max = (r.width() / (typography::CELL_WIDTH * u32::from(s))).min(typography::MAX_CHARS as u32) as usize;
    if max == 0 { return; }
    // Slice only at Unicode scalar boundaries; no temporary string allocation.
    let end = text.char_indices().nth(max).map_or(text.len(), |(i,_)|i);
    let origin = Point { x:r.x(), y:r.y() + ((r.height()-height)/2) as i32 };
    let _ = typography::draw(surface,origin,&text[..end],s,color,r);
}
fn icon(surface:&mut Surface<'_>, r:Rect, symbol:Icon, d:&Design, color:u32) {
    let s = (d.metrics.icon_size / 8).clamp(1,8).min(r.width()/8).min(r.height()/8);
    if s==0 { return; }
    let at=Point{x:r.x()+((r.width()-8*s)/2) as i32,y:r.y()+((r.height()-8*s)/2) as i32};
    let _=icons::draw(surface,symbol,at,s as u8,color,r);
}
fn header(surface:&mut Surface<'_>, r:Rect, title:&str, d:&Design) -> u32 {
    let h=d.metrics.row_height.clamp(16,128).min(r.height());
    if let Some(head)=section(r,0,0,r.width(),h) {
        surface.fill(head,d.colors.button.normal);
        if let Some(t)=section(head,4,0,head.width().saturating_sub(4),head.height()) {
            label(surface,t,title,d,d.colors.text);
        }
    }
    h
}
struct List { r:Rect, y:u32, h:u32 }
impl List {
    fn new(r:Rect,y:u32,d:&Design)->Self { Self{r,y,h:d.metrics.row_height.clamp(16,128)} }
    fn next(&mut self)->Option<Rect> {
        // A partially visible last row is intentionally non-interactive.
        if self.r.height().saturating_sub(self.y)<self.h { return None; }
        let r=section(self.r,0,self.y,self.r.width(),self.h)?;
        self.y+=self.h;
        Some(r)
    }
    fn capacity(&self)->usize { (self.r.height().saturating_sub(self.y)/self.h) as usize }
}
fn row(surface:&mut Surface<'_>, r:Rect, symbol:Icon, name:&str, detail:&str, selected:bool,d:&Design) {
    let c=d.colors;
    if selected {surface.fill(r,c.accent);}
    let fg=if selected {c.on_accent}else{c.text};
    let muted=if selected {c.on_accent}else{c.muted};
    let icon_w=r.height().min(48).min(r.width());
    if let Some(area)=section(r,0,0,icon_w,r.height()){icon(surface,area,symbol,d,fg);}
    let remain=r.width().saturating_sub(icon_w);
    let detail_w=if detail.is_empty() || remain<120 {0}else{remain/3};
    if let Some(area)=section(r,icon_w,0,remain-detail_w,r.height()){label(surface,area,name,d,fg);}
    if let Some(area)=section(r,r.width()-detail_w,0,detail_w,r.height()){label(surface,area,detail,d,muted);}
}

pub fn files<'a>(surface:&mut Surface<'_>, bounds:Rect, dir:&Directory, query:&str,
    sort:FileSort, selected:Option<EntryId>, offset:usize, d:&Design)->Frame<'a>{
    let mut frame=Frame::default();
    let Some(r)=panel(surface,bounds,d) else{return frame};
    let y=header(surface,r,"Arquivos",d);
    let mut list=List::new(r,y,d);
    for e in dir.rows(query,sort).into_iter().skip(offset).take(list.capacity()){
        let Some(area)=list.next() else{break};
        let symbol=if e.kind==Kind::Directory{Icon::Folder}else{Icon::File};
        let detail=match e.logical_bytes {Some(n)=>format!("{} B",n),None=>alloc::string::String::new()};
        row(surface,area,symbol,&e.name,&detail,selected==Some(e.id),d);
        frame.add(area,Intent::File(e.id));
    }
    frame
}
pub fn tasks<'a>(surface:&mut Surface<'_>, bounds:Rect, manager:&TaskManager, query:&str,
    sort:ProcessSort,offset:usize,d:&Design)->Frame<'a>{
    let mut frame=Frame::default();
    let Some(r)=panel(surface,bounds,d) else{return frame};
    let y=header(surface,r,"Tarefas: CPU / RAM MiB",d);
    let mut list=List::new(r,y,d);
    for p in manager.view(query,sort).into_iter().skip(offset).take(list.capacity()){
        let Some(area)=list.next() else{break};
        let detail=match p.cpu_bp{
            Some(n)=>format!("{}.{:02}% / {}",n/100,n%100,p.resident_bytes/(1024*1024)),
            None=>format!("? / {}",p.resident_bytes/(1024*1024)),
        };
        row(surface,area,Icon::Tasks,&p.name,&detail,manager.selected()==Some(p.key),d);
        frame.add(area,Intent::Process(p.key));
    }
    frame
}
pub fn start<'a>(surface:&mut Surface<'_>,bounds:Rect,catalog:&'a Catalog,query:&str,d:&Design)->Frame<'a>{
    let mut frame=Frame::default();
    let Some(r)=panel(surface,bounds,d) else{return frame};
    let y=header(surface,r,"Iniciar",d);
    let mut list=List::new(r,y,d);
    for (app,_) in catalog.find(query,list.capacity()){
        let Some(area)=list.next() else{break};
        row(surface,area,Icon::Start,&app.text,"",false,d);
        frame.add(area,Intent::Launch(&app.target));
    }
    frame
}
pub fn search<'a>(surface:&mut Surface<'_>,bounds:Rect,authorized:&'a [Candidate],query:&str,d:&Design)->Frame<'a>{
    let mut frame=Frame::default();
    let Some(r)=panel(surface,bounds,d) else{return frame};
    let y=header(surface,r,"Pesquisa local",d);
    let mut list=List::new(r,y,d);
    for (item,_) in rank(authorized,query,list.capacity()){
        let Some(area)=list.next() else{break};
        row(surface,area,Icon::Search,&item.text,"",false,d);
        frame.add(area,Intent::SearchResult(&item.target));
    }
    frame
}
pub fn taskbar<'a>(surface:&mut Surface<'_>,bounds:Rect,bar:&Taskbar,d:&Design)->Frame<'a>{
    let mut frame=Frame::default();
    let Some(r)=panel(surface,bounds,d) else{return frame};
    let w=d.metrics.taskbar_height.clamp(24,144);
    let mut x=0;
    for (symbol,intent) in [(Icon::Start,Intent::Start),(Icon::Search,Intent::Search)]{
        if r.width().saturating_sub(x)<w{return frame}
        if let Some(area)=section(r,x,0,w,r.height()){
            surface.fill(area,d.colors.button.normal);
            icon(surface,area,symbol,d,d.colors.text);
            frame.add(area,intent);
        }
        x+=w;
    }
    for &id in bar.windows(){
        if r.width().saturating_sub(x)<w{break}
        if let Some(area)=section(r,x,0,w,r.height()){
            let active=bar.focused()==Some(id);
            let color=if active{d.colors.accent}else{d.colors.button.normal};
            surface.fill(area,color);
            let fg=if active{d.colors.on_accent}else if bar.is_minimized(id){d.colors.muted}else{d.colors.text};
            icon(surface,area,Icon::File,d,fg);
            frame.add(area,Intent::Focus(id));
        }
        x+=w;
    }
    frame
}
#[cfg(test)]
mod tests{
    use super::*;
    use alloc::vec;
    use crate::{explorer::Entry, preferences::Preferences, theme, processes::Process};
    fn design()->Design{theme::resolve(&Preferences::default(),false).unwrap()}
    #[test]
    fn files_hit_only_visible_rows_and_preserve_ids(){
        let mut pixels=vec![0;200*96];
        let mut s=Surface::new(&mut pixels,200,96,200).unwrap();
        let bounds=s.bounds();
        let dir=Directory::new(EntryId(1),vec![
            Entry{id:EntryId(2),name:"Docs".into(),kind:Kind::Directory,logical_bytes:None},
            Entry{id:EntryId(3),name:"A.txt".into(),kind:Kind::File,logical_bytes:Some(12)},
            Entry{id:EntryId(4),name:"B.txt".into(),kind:Kind::File,logical_bytes:Some(9)}
        ]).unwrap();
        let frame=files(&mut s,bounds,&dir,"",FileSort::Name,None,0,&design());
        assert_eq!(frame.regions().len(),2);
        assert_eq!(frame.hit(Point{x:1,y:31}),None);
        assert_eq!(frame.hit(Point{x:1,y:32}),Some(Intent::File(EntryId(2))));
        let frame=files(&mut s,bounds,&dir,"",FileSort::Name,None,1,&design());
        assert_eq!(frame.hit(Point{x:1,y:32}),Some(Intent::File(EntryId(3))));
    }
    #[test]
    fn process_click_retains_generation(){
        let mut pixels=vec![0;240*64];
        let mut s=Surface::new(&mut pixels,240,64,240).unwrap();
        let bounds=s.bounds();
        let key=ProcessKey{pid:7,generation:42};
        let mut m=TaskManager::default();
        m.replace(1,vec![Process{key,name:"Nimbo".into(),resident_bytes:2_097_152,cpu_bp:Some(25)}]).unwrap();
        let frame=tasks(&mut s,bounds,&m,"nim",ProcessSort::Cpu,0,&design());
        assert_eq!(frame.hit(Point{x:12,y:45}),Some(Intent::Process(key)));
    }
    #[test]
    fn launcher_and_search_keep_opaque_targets(){
        let mut pixels=vec![0;200*64];
        let mut s=Surface::new(&mut pixels,200,64,200).unwrap();
        let bounds=s.bounds();
        let mut catalog=Catalog::default();
        catalog.register(Candidate{text:"Fotos".into(),target:"genesis.photos".into()}).unwrap();
        assert_eq!(start(&mut s,bounds,&catalog,"fot",&design()).hit(Point{x:1,y:33}),Some(Intent::Launch("genesis.photos")));
        let entries=[Candidate{text:"Relatório".into(),target:"object:9".into()}];
        assert_eq!(search(&mut s,bounds,&entries,"rel",&design()).hit(Point{x:1,y:33}),Some(Intent::SearchResult("object:9")));
    }
    #[test]
    fn taskbar_clipping_and_focus_intent(){
        let mut pixels=vec![0;150*48];
        let mut s=Surface::new(&mut pixels,150,48,150).unwrap();
        let bounds=s.bounds();
        let mut bar=Taskbar::default();
        bar.opened(WindowId(8));bar.opened(WindowId(9));bar.focus(WindowId(8));
        let frame=taskbar(&mut s,bounds,&bar,&design());
        assert_eq!(frame.regions().len(),3);
        assert_eq!(frame.hit(Point{x:0,y:0}),Some(Intent::Start));
        assert_eq!(frame.hit(Point{x:48,y:0}),Some(Intent::Search));
        assert_eq!(frame.hit(Point{x:96,y:0}),Some(Intent::Focus(WindowId(8))));
        assert_eq!(frame.hit(Point{x:144,y:0}),None);
    }
    #[test]
    fn drawing_is_confined_to_panel_and_tiny_panels_have_no_rows(){
        let mut pixels=vec![9;80*80];
        let mut s=Surface::new(&mut pixels,80,80,80).unwrap();
        let dir=Directory::new(EntryId(1),Vec::new()).unwrap();
        let bounds=Rect::new(10,10,12,12).unwrap();
        let frame=files(&mut s,bounds,&dir,"",FileSort::Name,None,0,&design());
        assert!(frame.regions().is_empty());
        assert_eq!(s.pixel(Point{x:9,y:10}),Some(9));
        assert_eq!(s.pixel(Point{x:22,y:10}),Some(9));
        assert_ne!(s.pixel(Point{x:10,y:10}),Some(9));
    }
}
