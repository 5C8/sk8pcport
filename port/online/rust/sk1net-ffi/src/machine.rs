//! This machine's hardware IDs (`sk1net::hardware`), as the sign-in carries them.

use sk1net::hardware::{self, HardwareId};
use std::sync::OnceLock;

/// The IDs, read once.
pub fn hardware_ids() -> Vec<HardwareId> {
    static IDS: OnceLock<Vec<HardwareId>> = OnceLock::new();
    IDS.get_or_init(read).clone()
}

#[cfg(windows)]
fn read() -> Vec<HardwareId> {
    let guid = registry::value(r"SOFTWARE\Microsoft\Cryptography", "MachineGuid").map(|bytes| {
        let units: Vec<u16> = bytes.chunks_exact(2).map(|unit| u16::from_le_bytes([unit[0], unit[1]])).collect();
        String::from_utf16_lossy(&units).trim_end_matches('\0').to_owned()
    });
    let smbios = registry::value(r"SYSTEM\CurrentControlSet\Services\mssmbios\Data", "SMBiosData");
    hardware::from_windows(guid.as_deref(), smbios.as_deref())
}

#[cfg(target_os = "linux")]
fn read() -> Vec<HardwareId> {
    hardware::from_linux()
}

#[cfg(windows)]
mod registry {
    use std::ffi::c_void;

    type Key = *mut c_void;

    /// `HKEY_LOCAL_MACHINE`, 0x80000002: a predefined key is a 32-bit handle, extended by its sign.
    const LOCAL_MACHINE: i32 = i32::MIN + 2;
    const QUERY_VALUE: u32 = 0x0001;
    /// The 64-bit view: Windows shows a 32-bit game another `SOFTWARE`, which has no `MachineGuid`.
    const WOW64_64KEY: u32 = 0x0100;
    /// The longest value read.
    const MAX_VALUE: u32 = 1 << 20;

    #[link(name = "advapi32")]
    unsafe extern "system" {
        fn RegOpenKeyExW(key: Key, sub_key: *const u16, options: u32, access: u32, opened: *mut Key) -> i32;
        fn RegQueryValueExW(key: Key, name: *const u16, reserved: *mut u32, kind: *mut u32, data: *mut u8, size: *mut u32) -> i32;
        fn RegCloseKey(key: Key) -> i32;
    }

    fn wide(text: &str) -> Vec<u16> {
        text.encode_utf16().chain(std::iter::once(0)).collect()
    }

    /// The bytes of a value of a key under `HKEY_LOCAL_MACHINE`; `None` when it is not there or cannot be read.
    pub fn value(path: &str, name: &str) -> Option<Vec<u8>> {
        let (path, name) = (wide(path), wide(name));
        let mut key: Key = std::ptr::null_mut();
        let root = LOCAL_MACHINE as isize as Key;
        // SAFETY: both texts end in a zero, and `key` outlives the call.
        if unsafe { RegOpenKeyExW(root, path.as_ptr(), 0, QUERY_VALUE | WOW64_64KEY, &raw mut key) } != 0 {
            return None;
        }
        let read = || {
            let mut size = 0;
            // SAFETY: no buffer: the call only gives the value's size.
            if unsafe { RegQueryValueExW(key, name.as_ptr(), std::ptr::null_mut(), std::ptr::null_mut(), std::ptr::null_mut(), &raw mut size) } != 0
                || size > MAX_VALUE
            {
                return None;
            }
            let mut data = vec![0; size as usize];
            // SAFETY: `data` holds `size` bytes, and the call writes no more.
            if unsafe { RegQueryValueExW(key, name.as_ptr(), std::ptr::null_mut(), std::ptr::null_mut(), data.as_mut_ptr(), &raw mut size) } != 0 {
                return None;
            }
            data.truncate(size as usize);
            Some(data)
        };
        let data = read();
        // SAFETY: the key opened above, closed once.
        unsafe { RegCloseKey(key) };
        data
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// The server takes this machine's sign-in, and the 32-bit game's as a 64-bit program's: the installation's ID is
    /// among them.
    #[test]
    fn this_machine_s_ids_sign_in() {
        let ids = hardware_ids();
        assert_eq!(hardware::flaw(&ids), None);
        assert!(ids.iter().any(|id| id.kind == hardware::kind::MACHINE_ID), "the machine id");
        assert_eq!(hardware_ids(), ids);
    }
}
