//! Shared semantic colors and scaled layout tokens.
use crate::{preferences::{Preferences, Theme}, widgets::Palette};
#[derive(Clone,Copy,Debug,Eq,PartialEq)]
pub struct Colors {
    pub desktop:u32, pub panel:u32, pub text:u32, pub muted:u32,
    pub border:u32, pub accent:u32, pub on_accent:u32, pub button:Palette,
}
pub const LIGHT: Colors = Colors {
    desktop:0xe4eaf2,panel:0xffffff,text:0x17212f,muted:0x526174,
    border:0xc3cedb,accent:0x2155a8,on_accent:0xffffff,
    button:Palette {normal:0xe8eef6,hover:0xd4e2f3,pressed:0xc0d4ed,disabled:0xe9eaec},
};
pub const DARK: Colors = Colors {
    desktop:0x111827,panel:0x202b3a,text:0xf1f5f9,muted:0xb6c2d1,
    border:0x46566b,accent:0x8bbaff,on_accent:0x101a2b,
    button:Palette {normal:0x2e3c50,hover:0x3b4d66,pressed:0x4a607e,disabled:0x333a45},
};
#[derive(Clone,Copy,Debug,Eq,PartialEq)]
pub struct Metrics {pub spacing:u32,pub row_height:u32,pub taskbar_height:u32,pub icon_size:u32}
#[derive(Clone,Copy,Debug,Eq,PartialEq)]
pub struct Design {pub colors:Colors,pub metrics:Metrics,pub reduced_motion:bool}
#[derive(Clone,Copy,Debug,Eq,PartialEq)]
pub struct InvalidScale;
pub fn resolve(prefs:&Preferences,system_dark:bool) -> Result<Design,InvalidScale> {
    if !(75..=300).contains(&prefs.scale_percent) { return Err(InvalidScale); }
    let scale = |n:u32| (n*u32::from(prefs.scale_percent)+50)/100;
    let colors=match prefs.theme {Theme::Dark=>DARK,Theme::Light=>LIGHT,Theme::System=>if system_dark {DARK}else{LIGHT}};
    Ok(Design {colors,metrics:Metrics {spacing:scale(8),row_height:scale(32),
        taskbar_height:scale(48),icon_size:scale(16)},reduced_motion:prefs.reduced_motion})
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn resolves_explicit_and_system_theme() {
        let p=Preferences::default();
        assert_eq!(resolve(&p,true).unwrap().colors,DARK);
        assert_eq!(resolve(&p,false).unwrap().colors,LIGHT);
        let p=Preferences {theme:Theme::Light,..p};
        assert_eq!(resolve(&p,true).unwrap().colors,LIGHT);
    }
    #[test]
    fn scales_metrics_and_propagates_motion() {
        let p=Preferences {scale_percent:150,reduced_motion:true,..Preferences::default()};
        let d=resolve(&p,false).unwrap();
        assert_eq!(d.metrics.taskbar_height,72);
        assert_eq!(d.metrics.icon_size,24);
        assert!(d.reduced_motion);
        assert_eq!(resolve(&Preferences {scale_percent:301,..p},false),Err(InvalidScale));
    }
}
