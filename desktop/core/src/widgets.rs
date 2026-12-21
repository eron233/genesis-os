//! First reusable widget: opaque button with mouse capture semantics.
//! Caller routes release/focus loss even when pointer leaves the widget.
use crate::{geometry::{Point, Rect}, input::{Event, MouseButton}, raster::Surface};
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct Palette { pub normal: u32, pub hover: u32, pub pressed: u32, pub disabled: u32 }
pub struct Button { bounds: Rect, enabled: bool, hover: bool, armed: bool }
impl Button {
    pub fn new(bounds: Rect) -> Self { Self { bounds, enabled: true, hover: false, armed: false } }
    pub fn set_enabled(&mut self, enabled: bool) {
        self.enabled = enabled;
        if !enabled { self.armed = false; self.hover = false; }
    }
    fn inside(&self, at: Point) -> bool { self.enabled && self.bounds.contains(at) }
    /// True only for a valid left-button press followed by release inside.
    pub fn event(&mut self, event: Event) -> bool {
        match event {
            Event::Move(at) => { self.hover = self.inside(at); }
            Event::Button { at, button: MouseButton::Left, down } => {
                self.hover = self.inside(at);
                if down { self.armed = self.hover; }
                else {
                    let activate = self.armed && self.hover;
                    self.armed = false;
                    return activate;
                }
            }
            Event::FocusLost => { self.armed = false; self.hover = false; }
            _ => {}
        }
        false
    }
    pub fn draw(&self, surface: &mut Surface<'_>, palette: Palette) {
        let color = if !self.enabled { palette.disabled }
            else if self.armed && self.hover { palette.pressed }
            else if self.hover { palette.hover } else { palette.normal };
        surface.fill(self.bounds, color);
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    fn click(x: i32, down: bool) -> Event {
        Event::Button { at: Point { x, y: 1 }, button: MouseButton::Left, down }
    }
    #[test]
    fn activation_requires_press_and_release_inside() {
        let mut b = Button::new(Rect::new(0,0,10,10).unwrap());
        assert!(!b.event(click(1,false)));
        assert!(!b.event(click(1,true)));
        assert!(!b.event(click(20,false)));
        assert!(!b.event(click(20,true)));
        assert!(!b.event(click(1,false)));
        assert!(!b.event(click(1,true)));
        assert!(b.event(click(1,false)));
    }
    #[test]
    fn focus_loss_and_disable_cancel_press() {
        let mut b = Button::new(Rect::new(0,0,10,10).unwrap());
        b.event(click(1,true));
        b.event(Event::FocusLost);
        assert!(!b.event(click(1,false)));
        b.event(click(1,true));
        b.set_enabled(false);
        b.set_enabled(true);
        assert!(!b.event(click(1,false)));
    }
    #[test]
    fn paints_hover_color() {
        let mut pixels = [0;4];
        let mut s = Surface::new(&mut pixels,2,2,2).unwrap();
        let mut b = Button::new(Rect::new(0,0,1,1).unwrap());
        b.event(Event::Move(Point { x:0,y:0 }));
        b.draw(&mut s, Palette { normal:1, hover:2, pressed:3, disabled:4 });
        assert_eq!(s.pixel(Point { x:0,y:0 }), Some(2));
        assert_eq!(s.pixel(Point { x:1,y:1 }), Some(0));
    }
}
