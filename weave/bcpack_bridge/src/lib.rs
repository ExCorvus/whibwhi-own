//! The weave's entry point to bcpack-rs (Ahmet Dedeler, https://github.com/Ahmet-Dedeler/bcpack-rs, MIT OR Apache-2.0;
//! its entropy layer from Microsoft's MIT-licensed silicon-rans). BCPack is the packing the Windows console's hardware
//! takes off a texture while the storage engine reads it (Microsoft's public DSTORAGE_REQUEST_OPTIONS, BcpackMode);
//! the weave's storage library (xcrdapi.cpp) hands a piece here where the console's hardware would unpack it, and the
//! unpacked blocks go to their place. ExCorvus, 2026-12-01: "we will ofc say what methods we use, but we are not gonna
//! release any of the data that is making issues for us".

use std::sync::OnceLock;

/// The answers of [`whiwhi_bcpack_unpack`].
pub const UNPACKED: i32 = 0;
pub const NOT_YET: i32 = 1; // a mode this library does not unpack (yet): BC2 has none, BC6H's blocks are not rebuilt
pub const NOT_WHOLE_BLOCKS: i32 = 2;
pub const DID_NOT_DECODE: i32 = 3;
pub const OTHER_SIZE: i32 = 4;
pub const FELL: i32 = 5;
pub const BAD_ARGUMENTS: i32 = -1;

/// DSTORAGE_BCPACK_MODE (1 BC1, 2 BC2, 3 BC3, 4 BC4, 5 BC5, 6 BC6H, 7 BC7) as bcpack-rs's mode: its codec number is the
/// mode shifted by two (format::Mode::from_codec).
fn mode_of(dstorage_mode: u32) -> Option<bcpack::format::Mode> {
    if dstorage_mode == 0 || dstorage_mode > 7 {
        return None;
    }
    bcpack::format::Mode::from_codec((dstorage_mode << 2) as u8)
}

fn bc1_tables() -> &'static (bcpack::bc1::Window, bcpack::bc1::QuadTable) {
    static TABLES: OnceLock<(bcpack::bc1::Window, bcpack::bc1::QuadTable)> = OnceLock::new();
    TABLES.get_or_init(|| (bcpack::bc1::Window::default_table(), bcpack::bc1::QuadTable::default_table()))
}

/// Unpacks one piece: `src` holds the BCPack stream, `dst` receives exactly `dst_len` bytes of plain BCn blocks in the
/// order they lie in memory. On an answer other than [`UNPACKED`] nothing is written into `dst`, and `why` (when given)
/// receives the reason as text ending in a zero byte.
pub fn unpack(dstorage_mode: u32, src: &[u8], dst: &mut [u8]) -> Result<(), (i32, String)> {
    let mode = match mode_of(dstorage_mode) {
        Some(m) if m != bcpack::format::Mode::Bc6h => m,
        _ => return Err((NOT_YET, format!("BCPack mode {dstorage_mode}: not unpacked yet"))),
    };
    let block = mode.block_bytes();
    if dst.is_empty() || dst.len() % block != 0 {
        return Err((NOT_WHOLE_BLOCKS, format!("{} bytes are not whole {}-byte blocks", dst.len(), block)));
    }
    let (window, quads) = bc1_tables();
    let decoded = bcpack::decode_chunk(mode, src, dst.len() / block, window, quads)
        .map_err(|e| (DID_NOT_DECODE, format!("{} stream did not decode: {e}", mode.name())))?;
    if decoded.blocks.len() != dst.len() {
        return Err((OTHER_SIZE, format!("{} bytes decoded where {} were asked", decoded.blocks.len(), dst.len())));
    }
    dst.copy_from_slice(&decoded.blocks);
    Ok(())
}

/// The C entry the storage library calls.
///
/// # Safety
/// `src` must point to `src_len` readable bytes, `dst` to `dst_len` writable bytes, and `why`, when not null, to
/// `why_len` writable bytes.
#[no_mangle]
pub unsafe extern "C" fn whiwhi_bcpack_unpack(
    dstorage_mode: u32,
    src: *const u8,
    src_len: usize,
    dst: *mut u8,
    dst_len: usize,
    why: *mut u8,
    why_len: usize,
) -> i32 {
    let say = |text: &str| {
        if !why.is_null() && why_len > 0 {
            let n = text.len().min(why_len - 1);
            std::ptr::copy_nonoverlapping(text.as_ptr(), why, n);
            *why.add(n) = 0;
        }
    };
    if src.is_null() || dst.is_null() || src_len == 0 || dst_len == 0 {
        say("no source or no destination");
        return BAD_ARGUMENTS;
    }
    let src = std::slice::from_raw_parts(src, src_len);
    let dst = std::slice::from_raw_parts_mut(dst, dst_len);
    match std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| unpack(dstorage_mode, src, dst))) {
        Ok(Ok(())) => UNPACKED,
        Ok(Err((code, text))) => {
            say(&text);
            code
        }
        Err(_) => {
            say("the decoder fell (a panic)");
            FELL
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    // A synthetic BC1 stream from bcpack-rs's own test encoder (no game data): through the C entry it gives the same
    // blocks as bcpack-rs's decode_chunk, and a short destination is refused without writing.
    #[test]
    fn synthetic_bc1_through_the_entry() {
        let blocks = 256;
        let (stream, _symbols) = bcpack::encode::synthetic_bc1(7, blocks, 64);
        let (window, quads) = bc1_tables();
        let expected = bcpack::decode_chunk(bcpack::format::Mode::Bc1, &stream, blocks, window, quads)
            .expect("bcpack-rs decodes its own synthetic stream");
        let mut out = vec![0xEEu8; blocks * 8];
        let mut why = [0u8; 128];
        let r = unsafe {
            whiwhi_bcpack_unpack(1, stream.as_ptr(), stream.len(), out.as_mut_ptr(), out.len(), why.as_mut_ptr(), why.len())
        };
        assert_eq!(r, UNPACKED);
        assert_eq!(out, expected.blocks);

        let mut odd = vec![0xEEu8; 12];
        let r = unsafe {
            whiwhi_bcpack_unpack(1, stream.as_ptr(), stream.len(), odd.as_mut_ptr(), odd.len(), why.as_mut_ptr(), why.len())
        };
        assert_eq!(r, NOT_WHOLE_BLOCKS);
        assert!(odd.iter().all(|&b| b == 0xEE));
    }

    #[test]
    fn modes_not_unpacked_say_not_yet() {
        let src = [0u8; 16];
        let mut dst = [0u8; 16];
        for mode in [0u32, 2, 6, 8] {
            assert_eq!(unpack(mode, &src, &mut dst).unwrap_err().0, NOT_YET);
        }
    }
}
