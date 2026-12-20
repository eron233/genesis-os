//! Local application catalog for the Start menu. No execution or Windows registration.
use alloc::vec::Vec;
use crate::file_search::{Candidate, rank};

#[derive(Default)]
pub struct Catalog { entries: Vec<Candidate> }
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Error { Invalid, Duplicate, Full }
impl Catalog {
    /// 'target' is a stable application ID, not a command line or executable path.
    pub fn register(&mut self, entry: Candidate) -> Result<(), Error> {
        if entry.text.is_empty() || entry.text.len() > 256 || entry.target.is_empty()
            || entry.target.len() > 128 || !entry.target.bytes().all(|b|
                b.is_ascii_alphanumeric() || matches!(b, b'.' | b'_' | b'-')) {
            return Err(Error::Invalid);
        }
        if self.entries.iter().any(|e| e.target == entry.target) { return Err(Error::Duplicate); }
        if self.entries.len() == 4096 { return Err(Error::Full); }
        self.entries.push(entry);
        Ok(())
    }
    pub fn find(&self, query: &str, limit: usize) -> Vec<(&Candidate, i32)> {
        rank(&self.entries, query, limit)
    }
    pub fn resolve(&self, id: &str) -> Option<&Candidate> {
        self.entries.iter().find(|e| e.target == id)
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    fn c(name: &str, id: &str) -> Candidate { Candidate { text: name.into(), target: id.into() } }
    #[test]
    fn register_search_and_resolve() {
        let mut m = Catalog::default();
        m.register(c("Arquivos", "genesis.files")).unwrap();
        m.register(c("Fotos", "genesis.photos")).unwrap();
        assert_eq!(m.find("arq", 10)[0].0.target, "genesis.files");
        assert!(m.resolve("genesis.photos").is_some());
        assert_eq!(m.register(c("Other", "genesis.photos")), Err(Error::Duplicate));
        assert_eq!(m.register(c("Other", "exec --arg")), Err(Error::Invalid));
    }
}
