use super::*;

// spec: WIN32-GDI-15, WIN32-GDI-19
#[test]
fn memory_fonts_are_native_but_file_names_pass_through_wine() {
    let mut registry = Registry::default();
    register(&mut registry);
    for name in [
        "AddFontResourceA",
        "AddFontResourceW",
        "RemoveFontResourceA",
        "RemoveFontResourceW",
        "AddFontResourceExA",
        "AddFontResourceExW",
        "RemoveFontResourceExA",
        "RemoveFontResourceExW",
    ] {
        assert_eq!(registry.level("gdi32.dll", name), None);
    }
    for name in ["AddFontMemResourceEx", "RemoveFontMemResourceEx"] {
        assert_eq!(
            registry.level("gdi32.dll", name),
            Some(adv_abi::ImplementationLevel::Implement)
        );
    }
    assert!(registry.signature_conflicts().is_empty());
}
