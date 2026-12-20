#![no_std]
#![forbid(unsafe_code)]
// Portable desktop algorithms only. No kernel or Win32 bindings.
extern crate alloc;
pub mod task_filter;
pub mod file_search;
pub mod photo_cache;
pub mod shell;
pub mod storage;
pub mod explorer;
pub mod processes;
pub mod launcher;
pub mod notifications;
pub mod preferences;
pub mod services;
pub mod geometry;
pub mod raster;
pub mod input;
pub mod workspace;
pub mod widgets;
pub mod typography;
pub mod icons;
pub mod theme;
pub mod app_views;
pub mod compositor;
pub mod kernel_diagnostics;
