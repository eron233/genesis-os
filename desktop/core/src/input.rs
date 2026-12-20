//! Normalized local input events. Hardware drivers and trusted routing are separate.
use crate::geometry::Point;
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum MouseButton { Left, Right, Middle }
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Key { Tab, Escape, Enter, Space, Left, Right, Up, Down, Other(u16) }
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct Modifiers { pub shift: bool, pub ctrl: bool, pub alt: bool, pub super_key: bool }
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Event {
    Move(Point),
    Button { at: Point, button: MouseButton, down: bool },
    Scroll { at: Point, horizontal: i16, vertical: i16 },
    Key { key: Key, down: bool, repeat: bool, modifiers: Modifiers },
    Text(char),
    FocusLost,
}
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Shortcut { TaskSwitcher, StartMenu, TaskManager }
/// Recognize only initial key presses and exact modifier combinations.
/// Other events remain for the focused client; this does not capture input.
pub fn shortcut(event: Event) -> Option<Shortcut> {
    let Event::Key { key, down: true, repeat: false, modifiers: m } = event else { return None };
    match key {
        Key::Tab if m.alt && !m.shift && !m.ctrl && !m.super_key => Some(Shortcut::TaskSwitcher),
        Key::Space if m.super_key && !m.shift && !m.ctrl && !m.alt => Some(Shortcut::StartMenu),
        Key::Escape if m.ctrl && m.shift && !m.alt && !m.super_key => Some(Shortcut::TaskManager),
        _ => None,
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn exact_shortcut_and_no_repeat() {
        let modifiers = Modifiers { ctrl: true, shift: true, ..Modifiers::default() };
        assert_eq!(shortcut(Event::Key { key: Key::Escape, down: true, repeat: false, modifiers }), Some(Shortcut::TaskManager));
        assert_eq!(shortcut(Event::Key { key: Key::Escape, down: true, repeat: true, modifiers }), None);
        assert_eq!(shortcut(Event::Key { key: Key::Escape, down: false, repeat: false, modifiers }), None);
        assert_eq!(shortcut(Event::Key { key: Key::Escape, down: true, repeat: false, modifiers: Modifiers { alt: true, ..modifiers } }), None);
    }
}
