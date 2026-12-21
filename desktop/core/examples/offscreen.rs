//! Host-only proof fixture. Produces PPM from synthetic data; not a bootable desktop.
use genesis_desktop_core::{app_views,compositor::Compositor,geometry::Rect,raster::Surface,
    explorer::{Directory,Entry,EntryId,Kind,Sort},processes::{TaskManager,Process,ProcessKey,Sort as PSort},
    preferences::Preferences,theme,shell::{Taskbar,WindowId},workspace::Window};
use std::{fs::File,io::{self,Write}};
fn main()->io::Result<()>{
    let d=theme::resolve(&Preferences::default(),false).unwrap();
    let mut c=Compositor::new(640,400,1,d.colors.desktop).unwrap();
    let dir=Directory::new(EntryId(1),vec![
        Entry{id:EntryId(2),name:"Documentos".into(),kind:Kind::Directory,logical_bytes:None},
        Entry{id:EntryId(3),name:"Foto.png".into(),kind:Kind::File,logical_bytes:Some(1024)}
    ]).unwrap();
    let mut a=vec![0;320*200];
    {
        let mut s=Surface::new(&mut a,320,200,320).unwrap();
        let b=s.bounds();app_views::files(&mut s,b,&dir,"",Sort::Name,None,0,&d);
    }
    c.add(Window{id:WindowId(1),bounds:Rect::new(20,20,320,200).unwrap(),workspace:0,minimized:false},a).unwrap();
    let mut m=TaskManager::default();
    m.replace(1,vec![Process{key:ProcessKey{pid:5,generation:1},name:"Arquivos".into(),resident_bytes:4*1024*1024,cpu_bp:Some(100)}]).unwrap();
    let mut b=vec![0;320*160];
    {
        let mut s=Surface::new(&mut b,320,160,320).unwrap();
        let r=s.bounds();app_views::tasks(&mut s,r,&m,"",PSort::Cpu,0,&d);
    }
    c.add(Window{id:WindowId(2),bounds:Rect::new(290,120,320,160).unwrap(),workspace:0,minimized:false},b).unwrap();
    let mut bar=Taskbar::default();bar.opened(WindowId(1));bar.opened(WindowId(2));bar.focus(WindowId(2));
    let mut output=vec![0;640*400];
    {
        let mut s=Surface::new(&mut output,640,400,640).unwrap();
        c.render(&mut s).unwrap();
        // Draw shell after composition; a real shell must own its own layer and route.
        app_views::taskbar(&mut s,Rect::new(0,352,640,48).unwrap(),&bar,&d);
    }
    let path=std::env::args().nth(1).unwrap_or_else(||"genesis-offscreen.ppm".into());
    let mut f=io::BufWriter::new(File::create(path)?);
    f.write_all(b"P6\n640 400\n255\n")?;
    for p in output{f.write_all(&[(p>>16) as u8,(p>>8) as u8,p as u8])?;}
    f.flush()
}
