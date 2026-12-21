//! Native taskbar view model; no window manager or application launching yet.
use alloc::vec::Vec;

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct WindowId(pub u64);

pub const MAX_WINDOWS: usize = 1024;

#[derive(Default)]
pub struct Taskbar {
    windows: Vec<WindowId>,
    focused: Option<WindowId>,
    minimized: Vec<WindowId>,
}
impl Taskbar {
    /// Returns false at capacity; duplicate delivery is idempotent.
    pub fn opened(&mut self, id: WindowId) -> bool {
        if self.windows.contains(&id) { return true; }
        if self.windows.len() == MAX_WINDOWS { return false; }
        self.windows.push(id);
        true
    }
    pub fn closed(&mut self, id: WindowId) {
        self.windows.retain(|&w| w != id);
        self.minimized.retain(|&w| w != id);
        if self.focused == Some(id) { self.focused = None; }
    }
    pub fn focus(&mut self, id: WindowId) -> bool {
        if !self.windows.contains(&id) { return false; }
        self.minimized.retain(|&w| w != id);
        self.focused = Some(id);
        true
    }
    pub fn minimize(&mut self, id: WindowId) -> bool {
        if !self.windows.contains(&id) { return false; }
        if !self.minimized.contains(&id) { self.minimized.push(id); }
        if self.focused == Some(id) { self.focused = None; }
        true
    }
    pub fn is_minimized(&self, id: WindowId) -> bool {
        self.minimized.contains(&id)
    }
    /// Apply only acknowledged compositor state, never treat this as a compositor command.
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
    #[test]
    fn minimize_restore_and_close() {
        let mut bar = Taskbar::default();
        let id = WindowId(1);
        assert!(!bar.minimize(id));
        assert!(bar.opened(id));
        assert!(bar.focus(id));
        assert!(bar.minimize(id));
        assert!(bar.minimize(id));
        assert_eq!(bar.focused(), None);
        assert!(bar.is_minimized(id));
        assert!(bar.focus(id));
        assert!(!bar.is_minimized(id));
        bar.minimize(id);
        bar.closed(id);
        assert!(!bar.is_minimized(id));
        assert!(!bar.focus(id));
    }
    #[test]
    fn capacity_and_duplicate_events() {
        let mut bar = Taskbar::default();
        for i in 0..MAX_WINDOWS {
            assert!(bar.opened(WindowId(i as u64)));
        }
        assert!(bar.opened(WindowId(0)));
        assert!(!bar.opened(WindowId(MAX_WINDOWS as u64)));
        bar.closed(WindowId(0));
        assert!(bar.opened(WindowId(MAX_WINDOWS as u64)));
    }
}
