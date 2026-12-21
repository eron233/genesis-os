//! In-process interface contracts for future userspace service adapters.
//! Not an IPC protocol, syscall ABI, or permission implementation.
use alloc::vec::Vec;
use crate::{explorer::{Directory, EntryId}, processes::{Process, TaskManager}, preferences::ENCODED_LEN};

#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum ServiceError { Unavailable, PermissionDenied, NotFound, Stale, Invalid, Capacity }
pub trait FileService {
    /// The service must check permissions before returning any directory metadata.
    fn directory(&mut self, id: EntryId) -> Result<Directory, ServiceError>;
}
pub struct ProcessSnapshot { pub sequence: u64, pub rows: Vec<Process> }
pub trait ProcessService {
    /// Only metadata authorized for the calling user; no process control.
    fn snapshot(&mut self) -> Result<ProcessSnapshot, ServiceError>;
}
pub fn refresh_tasks<S: ProcessService>(manager: &mut TaskManager, service: &mut S) -> Result<(), ServiceError> {
    let snapshot = service.snapshot()?;
    manager.replace(snapshot.sequence, snapshot.rows).map_err(|e| match e {
        crate::processes::Error::StaleSnapshot => ServiceError::Stale,
        crate::processes::Error::TooMany => ServiceError::Capacity,
        _ => ServiceError::Invalid,
    })
}
pub trait PreferenceService {
    /// None means absent; malformed existing storage must not silently be overwritten.
    fn load(&mut self) -> Result<Option<[u8; ENCODED_LEN]>, ServiceError>;
    /// Implementations must authenticate caller and guarantee atomic replacement.
    fn save_atomic(&mut self, data: &[u8; ENCODED_LEN]) -> Result<(), ServiceError>;
}
#[cfg(test)]
mod tests {
    use super::*;
    struct Empty { sequence: u64, denied: bool }
    impl ProcessService for Empty {
        fn snapshot(&mut self) -> Result<ProcessSnapshot, ServiceError> {
            if self.denied { return Err(ServiceError::PermissionDenied); }
            Ok(ProcessSnapshot { sequence: self.sequence, rows: Vec::new() })
        }
    }
    #[test]
    fn refresh_maps_failures_without_consuming_sequence() {
        let mut m = TaskManager::default();
        let mut service = Empty { sequence: 2, denied: true };
        assert_eq!(refresh_tasks(&mut m, &mut service), Err(ServiceError::PermissionDenied));
        service.denied = false;
        assert_eq!(refresh_tasks(&mut m, &mut service), Ok(()));
        assert_eq!(refresh_tasks(&mut m, &mut service), Err(ServiceError::Stale));
        service.sequence = 3;
        assert_eq!(refresh_tasks(&mut m, &mut service), Ok(()));
    }
}
