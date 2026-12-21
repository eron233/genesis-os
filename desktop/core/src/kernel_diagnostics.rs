//! Decode the GSD1 round-robin demonstration snapshot, not a process list.
//! The kernel-side producer is kernel/src/scheduler_snapshot.c.
pub const MAX_TASKS: usize = 64;
const HEADER: usize = 16;
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Error { Format, Count, Cursor, Sequence, Task, Stale }
#[derive(Clone, Debug, Eq, PartialEq)]
pub struct Snapshot {
    sequence: u64,
    count: usize,
    cursor: usize,
    tasks: [u64; MAX_TASKS],
}
impl Snapshot {
    pub fn decode(bytes: &[u8]) -> Result<Self, Error> {
        if bytes.len() < HEADER || &bytes[..4] != b"GSD1" { return Err(Error::Format); }
        let count = u16::from_le_bytes([bytes[4],bytes[5]]) as usize;
        let cursor = u16::from_le_bytes([bytes[6],bytes[7]]) as usize;
        if count > MAX_TASKS { return Err(Error::Count); }
        if bytes.len() != HEADER + 8*count { return Err(Error::Format); }
        if (count == 0 && cursor != 0) || (count != 0 && cursor >= count) { return Err(Error::Cursor); }
        let sequence = u64::from_le_bytes(bytes[8..16].try_into().map_err(|_| Error::Format)?);
        if sequence == 0 { return Err(Error::Sequence); }
        let mut tasks = [0; MAX_TASKS];
        for (i, chunk) in bytes[HEADER..].chunks_exact(8).enumerate() {
            let id = u64::from_le_bytes(chunk.try_into().map_err(|_| Error::Format)?);
            if id == 0 || tasks[..i].contains(&id) { return Err(Error::Task); }
            tasks[i] = id;
        }
        Ok(Self { sequence, count, cursor, tasks })
    }
    pub fn sequence(&self) -> u64 { self.sequence }
    pub fn tasks(&self) -> &[u64] { &self.tasks[..self.count] }
    pub fn next_task(&self) -> Option<u64> { self.tasks().get(self.cursor).copied() }
}
#[derive(Default)]
pub struct Receiver { latest: Option<Snapshot> }
impl Receiver {
    pub fn update(&mut self, bytes: &[u8]) -> Result<(), Error> {
        let next = Snapshot::decode(bytes)?;
        if self.latest.as_ref().is_some_and(|old| next.sequence <= old.sequence) {
            return Err(Error::Stale);
        }
        self.latest = Some(next);
        Ok(())
    }
    pub fn latest(&self) -> Option<&Snapshot> { self.latest.as_ref() }
}
#[cfg(test)]
mod tests {
    use super::*;
    const FIXTURE: [u8;32] = [
        b'G',b'S',b'D',b'1',2,0,1,0,42,0,0,0,0,0,0,0,
        7,0,0,0,0,0,0,0,2,1,0,0,0,0,0,0
    ];
    #[test]
    fn c_fixture_round_trip() {
        let s = Snapshot::decode(&FIXTURE).unwrap();
        assert_eq!(s.sequence(),42);
        assert_eq!(s.tasks(), &[7,258]);
        assert_eq!(s.next_task(),Some(258));
    }
    #[test]
    fn invalid_input_and_duplicate_ids() {
        assert_eq!(Snapshot::decode(&FIXTURE[..31]),Err(Error::Format));
        let mut b=FIXTURE; b[4]=65;
        assert_eq!(Snapshot::decode(&b),Err(Error::Count));
        b=FIXTURE; b[6]=2;
        assert_eq!(Snapshot::decode(&b),Err(Error::Cursor));
        b=FIXTURE; b[8]=0;
        assert_eq!(Snapshot::decode(&b),Err(Error::Sequence));
        b=FIXTURE; b[24]=7; b[25]=0;
        assert_eq!(Snapshot::decode(&b),Err(Error::Task));
    }
    #[test]
    fn receiver_rejects_replay_and_preserves_last_good_snapshot() {
        let mut r=Receiver::default();
        r.update(&FIXTURE).unwrap();
        assert_eq!(r.update(&FIXTURE),Err(Error::Stale));
        assert_eq!(r.update(&FIXTURE[..2]),Err(Error::Format));
        assert_eq!(r.latest().unwrap().sequence(),42);
        let mut next=FIXTURE; next[8]=43;
        r.update(&next).unwrap();
        assert_eq!(r.latest().unwrap().sequence(),43);
    }
}
