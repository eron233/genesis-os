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

// Native inventory of unique file objects (not directory entries or disk blocks).
// A trusted VFS must supply a stable identity per volume and scan generation.
use alloc::collections::BTreeMap;
pub const MAX_OBJECTS: usize = 65_536;
#[derive(Clone, Copy, Debug, Eq, PartialEq, Ord, PartialOrd)]
pub struct ObjectId { pub volume: u64, pub object: u64, pub generation: u64 }
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum ScanError { Capacity, ConflictingSize, Overflow }
#[derive(Default)]
pub struct Inventory {
    objects: BTreeMap<ObjectId, u64>,
    usage: LogicalUsage,
}
impl Inventory {
    /// Returns true for a new object, false for a duplicate reference (e.g. hard link).
    pub fn add(&mut self, id: ObjectId, logical_bytes: u64) -> Result<bool, ScanError> {
        if let Some(old) = self.objects.get(&id) {
            return if *old == logical_bytes { Ok(false) } else { Err(ScanError::ConflictingSize) };
        }
        if self.objects.len() >= MAX_OBJECTS { return Err(ScanError::Capacity); }
        let mut next = self.usage;
        next.add_file(logical_bytes).map_err(|_| ScanError::Overflow)?;
        self.objects.insert(id, logical_bytes);
        self.usage = next;
        Ok(true)
    }
    pub fn usage(&self) -> LogicalUsage { self.usage }
}
#[cfg(test)]
mod inventory_tests {
    use super::*;
    fn id(volume: u64, object: u64) -> ObjectId { ObjectId { volume, object, generation: 1 } }
    #[test]
    fn dedup_is_per_volume_and_object() {
        let mut i = Inventory::default();
        assert_eq!(i.add(id(1,1), 10), Ok(true));
        assert_eq!(i.add(id(1,1), 10), Ok(false));
        assert_eq!(i.add(id(2,1), 20), Ok(true));
        assert_eq!(i.usage(), LogicalUsage { files: 2, bytes: 30 });
    }
    #[test]
    fn conflict_and_overflow_leave_inventory_unchanged() {
        let mut i = Inventory::default();
        i.add(id(1,1), u64::MAX).unwrap();
        assert_eq!(i.add(id(1,1), 0), Err(ScanError::ConflictingSize));
        assert_eq!(i.add(id(1,2), 1), Err(ScanError::Overflow));
        assert_eq!(i.add(id(1,2), 0), Ok(true));
        assert_eq!(i.usage(), LogicalUsage { files: 2, bytes: u64::MAX });
    }
}
