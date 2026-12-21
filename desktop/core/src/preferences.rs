//! Local preferences format v1. Serialization only; the OS must implement atomic storage.
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Theme { System, Light, Dark }
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Alignment { Left, Center }
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub struct Preferences {
    pub theme: Theme,
    pub alignment: Alignment,
    pub quiet: bool,
    pub reduced_motion: bool,
    pub show_hidden: bool,
    pub scale_percent: u16,
}
impl Default for Preferences {
    fn default() -> Self {
        Self { theme: Theme::System, alignment: Alignment::Left, quiet: false,
            reduced_motion: false, show_hidden: false, scale_percent: 100 }
    }
}
#[derive(Clone, Copy, Debug, Eq, PartialEq)]
pub enum Error { Format, Version, InvalidValue }
pub const ENCODED_LEN: usize = 10;
impl Preferences {
    pub fn encode(&self) -> Result<[u8; ENCODED_LEN], Error> {
        if !(75..=300).contains(&self.scale_percent) { return Err(Error::InvalidValue); }
        let theme = match self.theme { Theme::System => 0, Theme::Light => 1, Theme::Dark => 2 };
        let alignment = match self.alignment { Alignment::Left => 0, Alignment::Center => 1 };
        let flags = u8::from(self.quiet) | (u8::from(self.reduced_motion) << 1)
            | (u8::from(self.show_hidden) << 2);
        let [lo, hi] = self.scale_percent.to_le_bytes();
        Ok([b'G', b'D', b'P', b'F', 1, theme, alignment, flags, lo, hi])
    }
    pub fn decode(bytes: &[u8]) -> Result<Self, Error> {
        if bytes.len() != ENCODED_LEN || &bytes[..4] != b"GDPF" { return Err(Error::Format); }
        if bytes[4] != 1 { return Err(Error::Version); }
        let theme = match bytes[5] { 0 => Theme::System, 1 => Theme::Light, 2 => Theme::Dark, _ => return Err(Error::InvalidValue) };
        let alignment = match bytes[6] { 0 => Alignment::Left, 1 => Alignment::Center, _ => return Err(Error::InvalidValue) };
        let flags = bytes[7];
        let scale_percent = u16::from_le_bytes([bytes[8], bytes[9]]);
        if flags & !7 != 0 || !(75..=300).contains(&scale_percent) { return Err(Error::InvalidValue); }
        Ok(Self { theme, alignment, quiet: flags & 1 != 0, reduced_motion: flags & 2 != 0,
            show_hidden: flags & 4 != 0, scale_percent })
    }
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn round_trip() {
        let p = Preferences { theme: Theme::Dark, alignment: Alignment::Center, quiet: true,
            reduced_motion: true, show_hidden: true, scale_percent: 150 };
        assert_eq!(Preferences::decode(&p.encode().unwrap()), Ok(p));
        let d = Preferences::default();
        assert_eq!(Preferences::decode(&d.encode().unwrap()), Ok(d));
    }
    #[test]
    fn invalid_format_and_values() {
        let mut b = Preferences::default().encode().unwrap();
        assert_eq!(Preferences::decode(&b[..9]), Err(Error::Format));
        b[4] = 2;
        assert_eq!(Preferences::decode(&b), Err(Error::Version));
        b[4] = 1; b[7] = 128;
        assert_eq!(Preferences::decode(&b), Err(Error::InvalidValue));
        let p = Preferences { scale_percent: 0, ..Preferences::default() };
        assert_eq!(p.encode(), Err(Error::InvalidValue));
    }
}
