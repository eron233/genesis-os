//! Bounded local notification inbox. Source identity is assigned by a trusted service.
//! No network, persistence, actions or wall-clock access.
use alloc::{collections::VecDeque, string::String};

pub const MAX_NOTIFICATIONS: usize = 128;
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Error { InvalidText, SequenceExhausted }
#[derive(Clone, Debug, Eq, PartialEq)]
pub struct Notification {
    pub id: u64,
    pub source: u64,
    pub title: String,
    pub body: String,
    pub read: bool,
}
#[derive(Default)]
pub struct Inbox {
    next: u64,
    items: VecDeque<Notification>,
    quiet: bool,
}
impl Inbox {
    pub fn set_quiet(&mut self, quiet: bool) { self.quiet = quiet; }
    pub fn banners_enabled(&self) -> bool { !self.quiet }
    pub fn push(&mut self, source: u64, title: String, body: String) -> Result<u64, Error> {
        if title.trim().is_empty() || title.len() > 256 || body.len() > 2048
            || title.chars().any(char::is_control)
            || body.chars().any(|c| c.is_control() && c != '\n' && c != '\t') {
            return Err(Error::InvalidText);
        }
        let id = self.next.checked_add(1).ok_or(Error::SequenceExhausted)?;
        if self.items.len() == MAX_NOTIFICATIONS { self.items.pop_front(); }
        self.items.push_back(Notification { id, source, title, body, read: false });
        self.next = id;
        Ok(id)
    }
    pub fn items(&self) -> impl DoubleEndedIterator<Item = &Notification> { self.items.iter() }
    pub fn unread(&self) -> usize { self.items.iter().filter(|n| !n.read).count() }
    pub fn mark_read(&mut self, id: u64) -> bool {
        if let Some(n) = self.items.iter_mut().find(|n| n.id == id) {
            n.read = true;
            true
        } else { false }
    }
    pub fn dismiss(&mut self, id: u64) -> bool {
        let before = self.items.len();
        self.items.retain(|n| n.id != id);
        self.items.len() != before
    }
    pub fn clear(&mut self) { self.items.clear(); }
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn quiet_keeps_history_and_read_state() {
        let mut inbox = Inbox::default();
        inbox.set_quiet(true);
        let id = inbox.push(1, "Files".into(), "Done".into()).unwrap();
        assert!(!inbox.banners_enabled());
        assert_eq!(inbox.unread(), 1);
        assert!(inbox.mark_read(id));
        assert_eq!(inbox.unread(), 0);
        assert!(inbox.dismiss(id));
        assert!(!inbox.dismiss(id));
    }
    #[test]
    fn bounded_queue_and_monotonic_ids() {
        let mut inbox = Inbox::default();
        for _ in 0..=MAX_NOTIFICATIONS { inbox.push(2, "Title".into(), "".into()).unwrap(); }
        assert_eq!(inbox.items().count(), MAX_NOTIFICATIONS);
        assert_eq!(inbox.items().next().unwrap().id, 2);
        inbox.clear();
        assert_eq!(inbox.push(2, "Title".into(), "".into()).unwrap(), MAX_NOTIFICATIONS as u64 + 2);
    }
    #[test]
    fn invalid_input_and_exhaustion_preserve_state() {
        let mut inbox = Inbox::default();
        assert_eq!(inbox.push(1, "".into(), "".into()), Err(Error::InvalidText));
        assert_eq!(inbox.push(1, "a".repeat(257), "".into()), Err(Error::InvalidText));
        assert_eq!(inbox.push(1, "Title".into(), "a".repeat(2049)), Err(Error::InvalidText));
        inbox.next = u64::MAX;
        assert_eq!(inbox.push(1, "Title".into(), "".into()), Err(Error::SequenceExhausted));
        assert_eq!(inbox.items().count(), 0);
    }
}
