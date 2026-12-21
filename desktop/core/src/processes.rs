//! Read-only process view model. Kernel sampling and authorization are out of scope.
use alloc::{string::String, vec::Vec};
use crate::task_filter::{contains_ignore_case, glob_match};

#[derive(Clone, Copy, Debug, Eq, PartialEq, Ord, PartialOrd)]
pub struct ProcessKey { pub pid: u64, pub generation: u64 }
#[derive(Clone, Debug, Eq, PartialEq)]
pub struct Process {
    pub key: ProcessKey,
    pub name: String,
    pub resident_bytes: u64,
    /// Normalized share of total CPU capacity, 0..=10_000 basis points; absent until sampled.
    pub cpu_bp: Option<u16>,
}
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Sort { Name, Memory, Cpu }
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Error { TooMany, Invalid, DuplicatePid, StaleSnapshot }

#[derive(Default)]
pub struct TaskManager {
    sequence: Option<u64>,
    rows: Vec<Process>,
    selected: Option<ProcessKey>,
}
impl TaskManager {
    pub fn replace(&mut self, seq: u64, mut rows: Vec<Process>) -> Result<(), Error> {
        if self.sequence.is_some_and(|s| seq <= s) { return Err(Error::StaleSnapshot); }
        if rows.len() > 16_384 { return Err(Error::TooMany); }
        if rows.iter().any(|r| r.name.is_empty() || r.name.len() > 4096 || r.cpu_bp.is_some_and(|x| x > 10_000)) {
            return Err(Error::Invalid);
        }
        rows.sort_unstable_by_key(|p| p.key);
        if rows.windows(2).any(|p| p[0].key.pid == p[1].key.pid) { return Err(Error::DuplicatePid); }
        if self.selected.is_some_and(|key| !rows.iter().any(|p| p.key == key)) { self.selected = None; }
        self.rows = rows;
        self.sequence = Some(seq);
        Ok(())
    }
    pub fn select(&mut self, key: ProcessKey) -> bool {
        if !self.rows.iter().any(|r| r.key == key) { return false; }
        self.selected = Some(key);
        true
    }
    pub fn selected(&self) -> Option<ProcessKey> { self.selected }
    pub fn view(&self, query: &str, sort: Sort) -> Vec<&Process> {
        if query.len() > 256 { return Vec::new(); }
        let wildcard = query.contains('*') || query.contains('?');
        let mut rows: Vec<_> = self.rows.iter().filter(|r| if wildcard {
            glob_match(query, &r.name)
        } else { contains_ignore_case(&r.name, query) }).collect();
        rows.sort_unstable_by(|a,b| match sort {
            Sort::Name => a.name.cmp(&b.name),
            Sort::Memory => b.resident_bytes.cmp(&a.resident_bytes),
            Sort::Cpu => b.cpu_bp.cmp(&a.cpu_bp),
        }.then_with(|| a.key.cmp(&b.key)));
        rows
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    use alloc::vec;
    fn p(pid: u64, generation: u64, mem: u64) -> Process {
        Process { key: ProcessKey { pid, generation }, name: "Desktop".into(), resident_bytes: mem, cpu_bp: None }
    }
    #[test]
    fn reused_pid_does_not_preserve_selection() {
        let mut m = TaskManager::default();
        m.replace(1, vec![p(5,1,10)]).unwrap();
        assert!(m.select(p(5,1,10).key));
        m.replace(2, vec![p(5,2,20)]).unwrap();
        assert_eq!(m.selected(), None);
    }
    #[test]
    fn invalid_or_stale_update_preserves_rows() {
        let mut m = TaskManager::default();
        m.replace(4, vec![p(1,1,10), p(2,1,20)]).unwrap();
        assert_eq!(m.replace(3, Vec::new()), Err(Error::StaleSnapshot));
        assert_eq!(m.replace(5, vec![p(1,1,0),p(1,2,0)]), Err(Error::DuplicatePid));
        let mut bad = p(3,1,0); bad.cpu_bp = Some(10_001);
        assert_eq!(m.replace(5, vec![bad]), Err(Error::Invalid));
        let view = m.view("desk*", Sort::Memory);
        assert_eq!(view.len(), 2);
        assert_eq!(view[0].key.pid, 2);
    }
}
