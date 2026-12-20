//! Single-seat scene model: virtual desktops, stacking, focus and hit testing.
//! A trusted compositor must own IDs and validate clients. This is not that boundary.
use alloc::vec::Vec;
use crate::{geometry::{Point, Rect}, shell::{WindowId, MAX_WINDOWS}};
pub const MAX_WORKSPACES: u8 = 16;
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Error { Workspace, Duplicate, Capacity, Unknown }
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct Window { pub id: WindowId, pub bounds: Rect, pub workspace: u8, pub minimized: bool }
pub struct Scene { windows: Vec<Window>, active: u8, count: u8, focus: Option<WindowId> }
impl Scene {
    pub fn new(count: u8) -> Result<Self, Error> {
        if count == 0 || count > MAX_WORKSPACES { return Err(Error::Workspace); }
        Ok(Self { windows: Vec::new(), active: 0, count, focus: None })
    }
    pub fn window(&self, id: WindowId) -> Option<&Window> { self.windows.iter().find(|w| w.id == id) }
    pub fn active(&self) -> u8 { self.active }
    pub fn focused(&self) -> Option<WindowId> { self.focus }
    pub fn visible(&self) -> impl DoubleEndedIterator<Item=&Window> {
        self.windows.iter().filter(move |w| w.workspace == self.active && !w.minimized)
    }
    pub fn add(&mut self, window: Window) -> Result<(), Error> {
        if window.workspace >= self.count { return Err(Error::Workspace); }
        if self.windows.iter().any(|w| w.id == window.id) { return Err(Error::Duplicate); }
        if self.windows.len() >= MAX_WINDOWS { return Err(Error::Capacity); }
        self.windows.push(window);
        if window.workspace == self.active && !window.minimized { self.focus = Some(window.id); }
        Ok(())
    }
    fn repair_focus(&mut self) { self.focus = self.visible().next_back().map(|w| w.id); }
    pub fn switch(&mut self, workspace: u8) -> Result<(), Error> {
        if workspace >= self.count { return Err(Error::Workspace); }
        self.active = workspace;
        self.repair_focus();
        Ok(())
    }
    pub fn hit(&self, p: Point) -> Option<WindowId> {
        self.visible().rev().find(|w| w.bounds.contains(p)).map(|w| w.id)
    }
    pub fn raise(&mut self, id: WindowId) -> Result<(), Error> {
        let i = self.windows.iter().position(|w| w.id == id).ok_or(Error::Unknown)?;
        if self.windows[i].workspace != self.active { return Err(Error::Workspace); }
        let mut w = self.windows.remove(i);
        w.minimized = false;
        self.windows.push(w);
        self.focus = Some(id);
        Ok(())
    }
    pub fn minimize(&mut self, id: WindowId) -> Result<(), Error> {
        let w = self.windows.iter_mut().find(|w| w.id == id).ok_or(Error::Unknown)?;
        w.minimized = true;
        if self.focus == Some(id) { self.repair_focus(); }
        Ok(())
    }
    pub fn close(&mut self, id: WindowId) -> Result<(), Error> {
        let i = self.windows.iter().position(|w| w.id == id).ok_or(Error::Unknown)?;
        self.windows.remove(i);
        if self.focus == Some(id) { self.repair_focus(); }
        Ok(())
    }
    pub fn move_to(&mut self, id: WindowId, workspace: u8) -> Result<(), Error> {
        if workspace >= self.count { return Err(Error::Workspace); }
        let w = self.windows.iter_mut().find(|w| w.id == id).ok_or(Error::Unknown)?;
        w.workspace = workspace;
        if self.focus == Some(id) && workspace != self.active { self.repair_focus(); }
        Ok(())
    }
    pub fn set_bounds(&mut self, id: WindowId, bounds: Rect) -> Result<(), Error> {
        let w = self.windows.iter_mut().find(|w| w.id == id).ok_or(Error::Unknown)?;
        w.bounds = bounds;
        Ok(())
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    fn window(id: u64, workspace: u8) -> Window {
        Window { id: WindowId(id), bounds: Rect::new(0,0,10,10).unwrap(), workspace, minimized: false }
    }
    #[test]
    fn stacking_minimize_and_restore() {
        let mut s = Scene::new(2).unwrap();
        s.add(window(1,0)).unwrap();
        s.add(window(2,0)).unwrap();
        let p = Point { x: 1, y: 1 };
        assert_eq!(s.hit(p), Some(WindowId(2)));
        s.minimize(WindowId(2)).unwrap();
        assert_eq!(s.focused(), Some(WindowId(1)));
        assert_eq!(s.hit(p), Some(WindowId(1)));
        s.raise(WindowId(2)).unwrap();
        assert_eq!(s.hit(p), Some(WindowId(2)));
        s.close(WindowId(2)).unwrap();
        assert_eq!(s.focused(), Some(WindowId(1)));
    }
    #[test]
    fn workspace_isolation_and_invalid_requests() {
        let mut s = Scene::new(2).unwrap();
        s.add(window(1,0)).unwrap();
        s.add(window(2,1)).unwrap();
        assert_eq!(s.raise(WindowId(2)), Err(Error::Workspace));
        assert_eq!(s.add(window(1,1)), Err(Error::Duplicate));
        assert_eq!(s.switch(2), Err(Error::Workspace));
        assert_eq!(s.focused(), Some(WindowId(1)));
        s.move_to(WindowId(1),1).unwrap();
        assert_eq!(s.focused(), None);
        assert_eq!(s.hit(Point { x: 1, y: 1 }), None);
        s.switch(1).unwrap();
        assert_eq!(s.visible().count(), 2);
        assert_eq!(s.focused(), Some(WindowId(2)));
    }
}
