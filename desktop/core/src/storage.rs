//! Logical file-size accounting only, not filesystem traversal or physical usage.
//! Caller must provide deduplicated, authorized file entries.
#[derive(Clone, Copy, Debug, Default, Eq, PartialEq)]
pub struct LogicalUsage {
    pub files: u64,
    pub bytes: u64,
}
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct Overflow;
impl LogicalUsage {
    pub fn add_file(&mut self, bytes: u64) -> Result<(), Overflow> {
        let files = self.files.checked_add(1).ok_or(Overflow)?;
        let bytes = self.bytes.checked_add(bytes).ok_or(Overflow)?;
        *self = Self { files, bytes };
        Ok(())
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn counts_empty_and_nonempty_files() {
        let mut usage = LogicalUsage::default();
        usage.add_file(0).unwrap();
        usage.add_file(42).unwrap();
        assert_eq!(usage, LogicalUsage { files: 2, bytes: 42 });
    }
    #[test]
    fn overflow_is_atomic() {
        let mut usage = LogicalUsage { files: 2, bytes: u64::MAX };
        let before = usage;
        assert_eq!(usage.add_file(1), Err(Overflow));
        assert_eq!(usage, before);
        let mut usage = LogicalUsage { files: u64::MAX, bytes: 0 };
        let before = usage;
        assert_eq!(usage.add_file(0), Err(Overflow));
        assert_eq!(usage, before);
    }
}
