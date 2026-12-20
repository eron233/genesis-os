//! Software drawing into caller-owned pixels. XRGB8888 words: 0x00RRGGBB.
//! No hardware framebuffer, alpha compositing, allocation or device access.
use crate::geometry::{Point, Rect};

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Error { Dimensions, Stride, Buffer }
pub const MAX_DIMENSION: usize = 8192;
pub struct Surface<'a> {
    pixels: &'a mut [u32],
    width: usize,
    height: usize,
    stride: usize,
}
impl<'a> Surface<'a> {
    pub fn new(pixels: &'a mut [u32], width: usize, height: usize, stride: usize) -> Result<Self, Error> {
        if width == 0 || height == 0 || width > MAX_DIMENSION || height > MAX_DIMENSION {
            return Err(Error::Dimensions);
        }
        if stride < width { return Err(Error::Stride); }
        let required = (height - 1).checked_mul(stride).and_then(|n| n.checked_add(width)).ok_or(Error::Buffer)?;
        if pixels.len() < required { return Err(Error::Buffer); }
        Ok(Self { pixels, width, height, stride })
    }
    pub fn bounds(&self) -> Rect {
        Rect::new(0, 0, self.width as u32, self.height as u32).expect("validated dimensions")
    }
    pub fn fill(&mut self, rect: Rect, color: u32) {
        let Some(r) = self.bounds().intersection(rect) else { return };
        for y in r.y() as usize..r.bottom() as usize {
            let start = y * self.stride + r.x() as usize;
            let end = y * self.stride + r.right() as usize;
            self.pixels[start..end].fill(color & 0x00ff_ffff);
        }
    }
    pub fn pixel(&self, p: Point) -> Option<u32> {
        if !self.bounds().contains(p) { return None; }
        Some(self.pixels[p.y as usize * self.stride + p.x as usize] & 0x00ff_ffff)
    }
    /// Copy a tightly packed, opaque source; clipping preserves source coordinates.
    pub fn blit(&mut self, dest: Rect, source: &[u32]) -> Result<(), Error> {
        self.blit_clipped(dest, source, self.bounds())
    }
    /// Copy only the intersection of destination, surface and damage clip.
    pub fn blit_clipped(&mut self, dest: Rect, source: &[u32], clip: Rect) -> Result<(), Error> {
        let w = dest.width() as usize;
        let h = dest.height() as usize;
        if w > MAX_DIMENSION || h > MAX_DIMENSION { return Err(Error::Dimensions); }
        let required = w.checked_mul(h).ok_or(Error::Buffer)?;
        if source.len() != required { return Err(Error::Buffer); }
        let Some(r) = self.bounds().intersection(dest).and_then(|r| r.intersection(clip)) else { return Ok(()) };
        let sx = (i64::from(r.x()) - i64::from(dest.x())) as usize;
        let sy = (i64::from(r.y()) - i64::from(dest.y())) as usize;
        let n = r.width() as usize;
        for row in 0..r.height() as usize {
            let from = (sy + row) * w + sx;
            let to = (r.y() as usize + row) * self.stride + r.x() as usize;
            for (d, s) in self.pixels[to..to+n].iter_mut().zip(&source[from..from+n]) {
                *d = *s & 0x00ff_ffff;
            }
        }
        Ok(())
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn clipped_fill_does_not_touch_padding() {
        let mut pixels = [9; 12];
        {
            let mut s = Surface::new(&mut pixels, 3, 3, 4).unwrap();
            s.fill(Rect::new(-1, 1, 3, 4).unwrap(), 0xff00_0011);
            assert_eq!(s.pixel(Point { x: 0, y: 1 }), Some(17));
            assert_eq!(s.pixel(Point { x: -1, y: 1 }), None);
        }
        assert_eq!(pixels, [9,9,9,9,17,17,9,9,17,17,9,9]);
    }
    #[test]
    fn clipped_blit_preserves_source_offset() {
        let mut pixels = [0; 4];
        let mut s = Surface::new(&mut pixels, 2, 2, 2).unwrap();
        s.blit(Rect::new(-1, -1, 2, 2).unwrap(), &[1,2,3,4]).unwrap();
        assert_eq!(s.pixel(Point { x: 0, y: 0 }), Some(4));
        assert_eq!(s.pixel(Point { x: 1, y: 0 }), Some(0));
    }
    #[test]
    fn rejects_bad_buffers_before_writing() {
        let mut pixels = [7; 4];
        assert!(matches!(Surface::new(&mut pixels, 3, 2, 2), Err(Error::Stride)));
        assert!(matches!(Surface::new(&mut pixels, 3, 2, usize::MAX), Err(Error::Buffer)));
        let mut s = Surface::new(&mut pixels, 2, 2, 2).unwrap();
        assert_eq!(s.blit(Rect::new(0,0,2,2).unwrap(), &[1]), Err(Error::Buffer));
        assert_eq!(pixels, [7;4]);
    }
}
