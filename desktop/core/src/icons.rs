//! Original monochrome diagnostic icons. Eight rows, MSB on the left.
use crate::{geometry::{Point,Rect}, raster::Surface};
#[derive(Clone,Copy,Debug,Eq,PartialEq)]
pub enum Icon { Start, Search, Folder, File, Tasks, Settings, Photo, Disk, Globe, Close, Minimize, Maximize }
#[derive(Clone,Copy,Debug,Eq,PartialEq)]
pub enum Error { Scale, Coordinates }
pub fn bitmap(icon: Icon) -> [u8;8] {
    match icon {
        Icon::Start => [0xee,0xee,0xee,0,0xee,0xee,0xee,0],
        Icon::Search => [0x38,0x44,0x82,0x82,0x44,0x3a,0x05,0x02],
        Icon::Folder => [0,0x70,0x8f,0xff,0x81,0x81,0xff,0],
        Icon::File => [0x78,0x4c,0x4a,0x7e,0x42,0x5a,0x42,0x7e],
        Icon::Tasks => [0,0x81,0x85,0x95,0x95,0xb5,0xff,0],
        Icon::Settings => [0x24,0x7e,0xe7,0xc3,0xc3,0xe7,0x7e,0x24],
        Icon::Photo => [0xff,0x81,0xa1,0x81,0x89,0x95,0xa3,0xff],
        Icon::Disk => [0x7e,0x42,0x5a,0x42,0x7e,0x42,0x4a,0x7e],
        Icon::Globe => [0x3c,0x5a,0x99,0xff,0x99,0x99,0x5a,0x3c],
        Icon::Close => [0,0x42,0x24,0x18,0x18,0x24,0x42,0],
        Icon::Minimize => [0,0,0,0,0,0,0x7e,0],
        Icon::Maximize => [0,0x7e,0x42,0x42,0x42,0x42,0x7e,0],
    }
}
pub fn draw(surface: &mut Surface<'_>, icon: Icon, at: Point, scale: u8,
    color: u32, clip: Rect) -> Result<(), Error> {
    if !(1..=8).contains(&scale) { return Err(Error::Scale); }
    let s = u32::from(scale);
    let bounds = Rect::new(at.x,at.y,8*s,8*s).ok_or(Error::Coordinates)?;
    let Some(visible) = bounds.intersection(clip).and_then(|r|r.intersection(surface.bounds())) else { return Ok(()); };
    for (y,bits) in bitmap(icon).iter().copied().enumerate() {
        for x in 0..8u32 {
            if bits & (1u8 << (7-x)) == 0 { continue; }
            let rect = Rect::new(at.x+(x*s) as i32,at.y+(y as u32*s) as i32,s,s).ok_or(Error::Coordinates)?;
            if let Some(r) = rect.intersection(visible) { surface.fill(r,color); }
        }
    }
    Ok(())
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn clipped_scaled_icon() {
        let mut pixels = [0;16];
        let mut s = Surface::new(&mut pixels,4,4,4).unwrap();
        let clip = Rect::new(0,0,1,1).unwrap();
        draw(&mut s,Icon::Start,Point{x:0,y:0},2,8,clip).unwrap();
        assert_eq!(s.pixel(Point{x:0,y:0}),Some(8));
        assert_eq!(pixels.iter().filter(|&&p|p==8).count(),1);
    }
    #[test]
    fn invalid_scale_and_position() {
        let mut pixels = [5;4];
        let mut s = Surface::new(&mut pixels,2,2,2).unwrap();
        let clip = s.bounds();
        assert_eq!(draw(&mut s,Icon::Close,Point{x:0,y:0},0,8,clip),Err(Error::Scale));
        assert_eq!(draw(&mut s,Icon::Close,Point{x:i32::MAX,y:0},1,8,clip),Err(Error::Coordinates));
        assert_eq!(pixels,[5;4]);
    }
}
