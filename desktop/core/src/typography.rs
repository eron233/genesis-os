//! Original diagnostic bitmap alphabet; no external fonts, shaping or font parser.
//! ASCII letters display as capitals; precomposed Portuguese accents are supported.
use crate::{geometry::{Point, Rect}, raster::Surface};
pub const MAX_CHARS: usize = 512;
pub const GLYPH_HEIGHT: u32 = 10;
pub const CELL_WIDTH: u32 = 6;
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Error { Scale, TooLong, Coordinates }
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct Glyph(pub [u8; 10]);

fn base(c: char) -> [u8; 7] {
    match c {
        'A' => [14,17,17,31,17,17,17], 'B' => [30,17,17,30,17,17,30],
        'C' => [14,17,16,16,16,17,14], 'D' => [30,17,17,17,17,17,30],
        'E' => [31,16,16,30,16,16,31], 'F' => [31,16,16,30,16,16,16],
        'G' => [14,17,16,23,17,17,15], 'H' => [17,17,17,31,17,17,17],
        'I' => [14,4,4,4,4,4,14], 'J' => [7,2,2,2,18,18,12],
        'K' => [17,18,20,24,20,18,17], 'L' => [16,16,16,16,16,16,31],
        'M' => [17,27,21,21,17,17,17], 'N' => [17,25,21,19,17,17,17],
        'O' => [14,17,17,17,17,17,14], 'P' => [30,17,17,30,16,16,16],
        'Q' => [14,17,17,17,21,18,13], 'R' => [30,17,17,30,20,18,17],
        'S' => [15,16,16,14,1,1,30], 'T' => [31,4,4,4,4,4,4],
        'U' => [17,17,17,17,17,17,14], 'V' => [17,17,17,17,17,10,4],
        'W' => [17,17,17,21,21,27,17], 'X' => [17,17,10,4,10,17,17],
        'Y' => [17,17,10,4,4,4,4], 'Z' => [31,1,2,4,8,16,31],
        '0' => [14,17,19,21,25,17,14], '1' => [4,12,4,4,4,4,14],
        '2' => [14,17,1,2,4,8,31], '3' => [30,1,1,14,1,1,30],
        '4' => [2,6,10,18,31,2,2], '5' => [31,16,16,30,1,1,30],
        '6' => [14,16,16,30,17,17,14], '7' => [31,1,2,4,8,8,8],
        '8' => [14,17,17,14,17,17,14], '9' => [14,17,17,15,1,1,14],
        ' ' => [0;7], '.' => [0,0,0,0,0,6,6], ',' => [0,0,0,0,0,6,4],
        ':' => [0,6,6,0,6,6,0], '-' => [0,0,0,31,0,0,0],
        '_' => [0,0,0,0,0,0,31], '/' => [1,1,2,4,8,16,16],
        '%' => [17,2,4,8,16,17,0], '+' => [0,4,4,31,4,4,0],
        '(' => [2,4,8,8,8,4,2], ')' => [8,4,2,2,2,4,8],
        '!' => [4,4,4,4,4,0,4], '?' => [14,17,1,2,4,0,4],
        _ => [31,17,21,21,17,17,31], // visible replacement box
    }
}
pub fn glyph(c: char) -> Glyph {
    let (letter, top, tail) = match c {
        'á'|'Á' => ('A',[2,4],0), 'é'|'É' => ('E',[2,4],0),
        'í'|'Í' => ('I',[2,4],0), 'ó'|'Ó' => ('O',[2,4],0),
        'ú'|'Ú' => ('U',[2,4],0), 'à'|'À' => ('A',[8,4],0),
        'â'|'Â' => ('A',[4,10],0), 'ê'|'Ê' => ('E',[4,10],0),
        'ô'|'Ô' => ('O',[4,10],0), 'ã'|'Ã' => ('A',[13,22],0),
        'õ'|'Õ' => ('O',[13,22],0), 'ü'|'Ü' => ('U',[10,0],0),
        'ç'|'Ç' => ('C',[0,0],6),
        _ => (c.to_ascii_uppercase(),[0,0],0),
    };
    let mut rows = [0;10];
    rows[..2].copy_from_slice(&top);
    rows[2..9].copy_from_slice(&base(letter));
    rows[9] = tail;
    Glyph(rows)
}
/// Measure a single line in pixels, including trailing cell spacing.
/// Each Unicode scalar consumes one cell; no normalization or bidi.
pub fn measure(text: &str, scale: u8) -> Result<u32, Error> {
    if !(1..=4).contains(&scale) { return Err(Error::Scale); }
    let n = text.chars().take(MAX_CHARS + 1).count();
    if n > MAX_CHARS { return Err(Error::TooLong); }
    Ok(n as u32 * CELL_WIDTH * u32::from(scale))
}
/// Draw a clipped single line, without heap allocation or modifying pixels outside clip.
pub fn draw(surface: &mut Surface<'_>, origin: Point, text: &str, scale: u8,
    color: u32, clip: Rect) -> Result<u32, Error> {
    let width = measure(text, scale)?;
    if width == 0 { return Ok(0); }
    let s = u32::from(scale);
    let bounds = Rect::new(origin.x, origin.y, width, GLYPH_HEIGHT*s).ok_or(Error::Coordinates)?;
    let Some(visible) = bounds.intersection(clip).and_then(|r| r.intersection(surface.bounds())) else {
        return Ok(width);
    };
    for (i,c) in text.chars().enumerate() {
        let rows = glyph(c).0;
        let x = origin.x + (i as u32 * CELL_WIDTH*s) as i32;
        for (row,bits) in rows.iter().copied().enumerate() {
            for col in 0..5u32 {
                if bits & (1u8 << (4-col)) == 0 { continue; }
                // Whole-line bounds above prove these coordinates cannot overflow.
                let rect = Rect::new(x + (col*s) as i32, origin.y + (row as u32*s) as i32,s,s)
                    .ok_or(Error::Coordinates)?;
                if let Some(r) = rect.intersection(visible) { surface.fill(r,color); }
            }
        }
    }
    Ok(width)
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn ascii_portuguese_and_fallback() {
        assert_eq!(glyph('a'),glyph('A'));
        assert_ne!(glyph('á'),glyph('a'));
        assert_ne!(glyph('ç'),glyph('c'));
        assert_eq!(glyph('漢'),glyph('🙂'));
        assert_eq!(glyph(' ').0,[0;10]);
    }
    #[test]
    fn bounded_measure() {
        assert_eq!(measure("Olá",2),Ok(36));
        assert_eq!(measure("",1),Ok(0));
        assert_eq!(measure("a",0),Err(Error::Scale));
        assert_eq!(measure(&"a".repeat(513),1),Err(Error::TooLong));
    }
    #[test]
    fn clipped_text_does_not_touch_other_pixels() {
        let mut pixels = [0;100];
        let mut s = Surface::new(&mut pixels,10,10,10).unwrap();
        let clip = Rect::new(2,2,1,1).unwrap();
        draw(&mut s,Point{x:0,y:0},"A",1,7,clip).unwrap();
        assert_eq!(s.pixel(Point{x:2,y:2}),Some(7));
        assert_eq!(s.pixel(Point{x:1,y:2}),Some(0));
        assert_eq!(pixels.iter().filter(|&&p|p==7).count(),1);
    }
    #[test]
    fn invalid_coordinates_do_not_paint() {
        let mut pixels = [3;4];
        let mut s = Surface::new(&mut pixels,2,2,2).unwrap();
        let clip = s.bounds();
        assert_eq!(draw(&mut s,Point{x:i32::MAX,y:0},"A",1,7,clip),Err(Error::Coordinates));
        assert_eq!(pixels,[3;4]);
    }
}
