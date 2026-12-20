//! Initial native shell model; no window manager or application launching yet.
use alloc::vec::Vec;

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct WindowId(pub u64);

#[derive(Default)]
pub struct Taskbar {
    windows: Vec<WindowId>,
    focused: Option<WindowId>,
}
impl Taskbar {
    pub fn opened(&mut self, id: WindowId) {
        if !self.windows.contains(&id) { self.windows.push(id); }
    }
    pub fn closed(&mut self, id: WindowId) {
        self.windows.retain(|&w| w != id);
        if self.focused == Some(id) { self.focused = None; }
    }
    pub fn focus(&mut self, id: WindowId) -> bool {
        if !self.windows.contains(&id) { return false; }
        self.focused = Some(id);
        true
    }
    pub fn windows(&self) -> &[WindowId] { &self.windows }
    pub fn focused(&self) -> Option<WindowId> { self.focused }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn duplicate_open_and_unknown_focus_are_safe() {
        let mut bar = Taskbar::default();
        let id = WindowId(1);
        bar.opened(id);
        bar.opened(id);
        assert_eq!(bar.windows(), &[id]);
        assert!(!bar.focus(WindowId(2)));
        assert!(bar.focus(id));
        assert_eq!(bar.focused(), Some(id));
    }
    #[test]
    fn close_clears_focus_without_selecting_another_window() {
        let mut bar = Taskbar::default();
        bar.opened(WindowId(1));
        bar.opened(WindowId(2));
        bar.focus(WindowId(1));
        bar.closed(WindowId(1));
        assert_eq!(bar.focused(), None);
        assert_eq!(bar.windows(), &[WindowId(2)]);
    }
}
