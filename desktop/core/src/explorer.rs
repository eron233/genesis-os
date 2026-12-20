//! File-browser view model. All entries must originate from an authorized VFS service.
//! IDs are opaque to this model, not paths or authorization tokens.
use alloc::{string::String, vec::Vec};
use crate::task_filter::{contains_ignore_case, glob_match};

#[derive(Clone, Copy, Debug, Eq, PartialEq, Ord, PartialOrd)]
pub struct EntryId(pub u64);
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Kind { Directory, File, Other }
#[derive(Clone, Debug, Eq, PartialEq)]
pub struct Entry {
    pub id: EntryId,
    pub name: String,
    pub kind: Kind,
    pub logical_bytes: Option<u64>,
}
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Sort { Name, Size }
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Error { TooManyEntries, InvalidEntry, DuplicateEntry, StaleDirectory }

/// A directory snapshot; no filesystem traversal, mutations or implicit access.
pub struct Directory {
    id: EntryId,
    entries: Vec<Entry>,
}
impl Directory {
    pub fn new(id: EntryId, mut entries: Vec<Entry>) -> Result<Self, Error> {
        if entries.len() > 16_384 { return Err(Error::TooManyEntries); }
        if entries.iter().any(|e| e.id == id || e.name.is_empty()
            || e.name.len() > 4096 || e.name.contains('/') || e.name.contains('\0')
            || e.name == "." || e.name == ".."
            || (e.kind == Kind::Directory && e.logical_bytes.is_some())) {
            return Err(Error::InvalidEntry);
        }
        entries.sort_unstable_by_key(|e| e.id);
        if entries.windows(2).any(|p| p[0].id == p[1].id) { return Err(Error::DuplicateEntry); }
        Ok(Self { id, entries })
    }
    pub fn id(&self) -> EntryId { self.id }
    pub fn rows(&self, query: &str, sort: Sort) -> Vec<&Entry> {
        if query.len() > 256 { return Vec::new(); }
        let wildcard = query.contains('*') || query.contains('?');
        let mut rows: Vec<_> = self.entries.iter().filter(|e| {
            if wildcard { glob_match(query, &e.name) }
            else { contains_ignore_case(&e.name, query) }
        }).collect();
        rows.sort_unstable_by(|a,b| {
            (b.kind == Kind::Directory).cmp(&(a.kind == Kind::Directory))
                .then_with(|| match sort {
                    Sort::Name => core::cmp::Ordering::Equal,
                    Sort::Size => b.logical_bytes.cmp(&a.logical_bytes),
                })
                .then_with(|| a.name.cmp(&b.name))
                .then_with(|| a.id.cmp(&b.id))
        });
        rows
    }
    pub fn child_directory(&self, id: EntryId) -> Option<EntryId> {
        self.entries.iter().find(|e| e.id == id && e.kind == Kind::Directory).map(|e| e.id)
    }
}
pub struct Browser { current: Directory, back: Vec<EntryId>, forward: Vec<EntryId> }
impl Browser {
    pub fn new(current: Directory) -> Self { Self { current, back: Vec::new(), forward: Vec::new() } }
    pub fn current(&self) -> &Directory { &self.current }
    pub fn enter(&mut self, next: Directory) -> Result<(), Error> {
        if self.current.child_directory(next.id()).is_none() { return Err(Error::StaleDirectory); }
        Self::remember(&mut self.back, self.current.id());
        self.forward.clear();
        self.current = next;
        Ok(())
    }
    pub fn back_target(&self) -> Option<EntryId> { self.back.last().copied() }
    pub fn forward_target(&self) -> Option<EntryId> { self.forward.last().copied() }
    pub fn back(&mut self, next: Directory) -> Result<(), Error> {
        if self.back_target() != Some(next.id()) { return Err(Error::StaleDirectory); }
        self.back.pop();
        Self::remember(&mut self.forward, self.current.id());
        self.current = next;
        Ok(())
    }
    pub fn forward(&mut self, next: Directory) -> Result<(), Error> {
        if self.forward_target() != Some(next.id()) { return Err(Error::StaleDirectory); }
        self.forward.pop();
        Self::remember(&mut self.back, self.current.id());
        self.current = next;
        Ok(())
    }
    fn remember(stack: &mut Vec<EntryId>, id: EntryId) {
        if stack.len() == 128 { stack.remove(0); }
        stack.push(id);
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    use alloc::vec;
    fn entry(id: u64, name: &str, kind: Kind) -> Entry {
        Entry { id: EntryId(id), name: name.into(), kind, logical_bytes: None }
    }
    fn root() -> Directory {
        Directory::new(EntryId(1), vec![entry(2,"Docs",Kind::Directory),entry(3,"photo.PNG",Kind::File)]).unwrap()
    }
    fn empty(id: u64) -> Directory { Directory::new(EntryId(id), Vec::new()).unwrap() }
    #[test]
    fn filters_and_directory_first() {
        let d = root();
        assert_eq!(d.rows("", Sort::Name)[0].id, EntryId(2));
        assert_eq!(d.rows("*.png", Sort::Name)[0].id, EntryId(3));
        assert_eq!(d.rows("DOC", Sort::Name).len(), 1);
        assert!(d.child_directory(EntryId(3)).is_none());
    }
    #[test]
    fn rejects_invalid_snapshot() {
        assert!(matches!(Directory::new(EntryId(1), vec![entry(2,"a",Kind::File),entry(2,"b",Kind::File)]),Err(Error::DuplicateEntry)));
        assert!(matches!(Directory::new(EntryId(1), vec![entry(2,"../x",Kind::File)]),Err(Error::InvalidEntry)));
    }
    #[test]
    fn navigation_requires_expected_snapshot() {
        let mut b = Browser::new(root());
        assert_eq!(b.enter(empty(3)), Err(Error::StaleDirectory));
        b.enter(empty(2)).unwrap();
        assert_eq!(b.back_target(), Some(EntryId(1)));
        assert_eq!(b.back(empty(99)), Err(Error::StaleDirectory));
        b.back(root()).unwrap();
        assert_eq!(b.forward_target(), Some(EntryId(2)));
        b.forward(empty(2)).unwrap();
        assert_eq!(b.current().id(), EntryId(2));
    }
}
