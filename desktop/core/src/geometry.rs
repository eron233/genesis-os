//! Integer, half-open pixel rectangles. No implicit coordinate wrapping.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct Point { pub x: i32, pub y: i32 }
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct Rect { x: i32, y: i32, right: i32, bottom: i32 }
impl Rect {
    pub fn new(x: i32, y: i32, width: u32, height: u32) -> Option<Self> {
        if width == 0 || height == 0 { return None; }
        let right = i32::try_from(i64::from(x) + i64::from(width)).ok()?;
        let bottom = i32::try_from(i64::from(y) + i64::from(height)).ok()?;
        Some(Self { x, y, right, bottom })
    }
    pub fn x(self) -> i32 { self.x }
    pub fn y(self) -> i32 { self.y }
    pub fn right(self) -> i32 { self.right }
    pub fn bottom(self) -> i32 { self.bottom }
    pub fn width(self) -> u32 { (i64::from(self.right) - i64::from(self.x)) as u32 }
    pub fn height(self) -> u32 { (i64::from(self.bottom) - i64::from(self.y)) as u32 }
    pub fn contains(self, p: Point) -> bool {
        p.x >= self.x && p.x < self.right && p.y >= self.y && p.y < self.bottom
    }
    pub fn intersection(self, other: Self) -> Option<Self> {
        let x = self.x.max(other.x);
        let y = self.y.max(other.y);
        let right = self.right.min(other.right);
        let bottom = self.bottom.min(other.bottom);
        (x < right && y < bottom).then_some(Self { x, y, right, bottom })
    }
    pub fn translate(self, dx: i32, dy: i32) -> Option<Self> {
        Some(Self { x: self.x.checked_add(dx)?, y: self.y.checked_add(dy)?,
            right: self.right.checked_add(dx)?, bottom: self.bottom.checked_add(dy)? })
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn half_open_and_intersection() {
        let a = Rect::new(-2, 0, 4, 4).unwrap();
        assert!(a.contains(Point { x: -2, y: 0 }));
        assert!(!a.contains(Point { x: 2, y: 1 }));
        assert_eq!(a.intersection(Rect::new(0, 2, 5, 3).unwrap()), Rect::new(0, 2, 2, 2));
        assert_eq!(a.intersection(Rect::new(2, 0, 1, 1).unwrap()), None);
    }
    #[test]
    fn invalid_and_overflow() {
        assert!(Rect::new(0, 0, 0, 1).is_none());
        assert!(Rect::new(i32::MAX, 0, 1, 1).is_none());
        assert!(Rect::new(i32::MAX - 1, 0, 1, 1).unwrap().translate(1, 0).is_none());
        assert_eq!(Rect::new(i32::MIN, 0, u32::MAX, 1).unwrap().width(), u32::MAX);
    }
}
