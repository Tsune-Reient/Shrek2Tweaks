#!/usr/bin/env python3
"""Import a compatible PC language edition into a local Shrek 2 installation."""
import argparse
import re
import shutil
import struct
import tempfile
from pathlib import Path
from importlib.util import spec_from_file_location, module_from_spec

TEXT_FILES = ("HpMenu", "HpDialog", "BumpDialog")
TEXTURES = ("10_Castle_Siege_Tex", "1_Shreks_Swamp_Tex", "3_The_Hunt_Tex",
            "4_FGM_PIB_Tex", "6_Hamlet_Tex", "EnvAnimsTx", "FGM_Potion_Menu",
            "SH_Fonts", "SH_Hud", "SH_Menu", "Shrek2_Univ_Tex", "storybookanimTX")
CUTSCENES = ("FGM_Intro", "HamletEndFarmHouse", "Hunt_FoodSigns1",
             "Hunt_GiantPumpkin", "Hunt_Peasant_Intro")


def locate(base, name, required=True):
    matches = [p for p in base.iterdir() if p.is_file() and p.name.casefold() == name.casefold()] if base.is_dir() else []
    if len(matches) > 1:
        raise ValueError(f"Ambiguous filename: {base / name}")
    if matches:
        return matches[0]
    if required:
        raise ValueError(f"Missing file: {base / name}")
    return None


def read_translation(path, encoding="utf-16"):
    raw = path.read_bytes()
    if raw.startswith((b"\xff\xfe", b"\xfe\xff")):
        encoding = "utf-16"
    text = raw.decode(encoding)
    if "\0" in text or not any(line.strip().casefold() == "[all]" for line in text.splitlines()):
        raise ValueError(f"Not a compatible localization file: {path}")
    keys = {line.split("=", 1)[0].strip().casefold() for line in text.splitlines() if "=" in line}
    return text, keys


def package_version(path):
    with path.open("rb") as f:
        header = f.read(12)
    if len(header) != 12 or header[:4] != b"\xc1\x83\x2a\x9e":
        raise ValueError(f"Not an Unreal package: {path}")
    return struct.unpack_from("<H", header, 4)[0]


def copy_optional(base, name, target):
    src = locate(base, name, required=False)
    if src:
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(src, target)


def install(system, edition, language, extension=None, speech_file=None, encoding="utf-16"):
    if (not re.fullmatch(r"[\w][\w -]{0,62}", language) or language.casefold() == "english"
            or language.endswith(" ") or language.upper() in {"CON", "PRN", "AUX", "NUL"}
            or re.fullmatch(r"(COM|LPT)[1-9]", language, re.I)):
        raise ValueError("Choose a non-English language name suitable for a folder.")
    if not locate(system, "game.exe", False) or not locate(system, "SHGame.u", False):
        raise ValueError("Choose the supported English PC game's System folder.")
    if language.casefold() == "russian" and extension is None and speech_file is None:
        # Keep the known retail Russian variant's exact validation and migration behavior.
        spec = spec_from_file_location("legacy_russian", Path(__file__).with_name("import-russian.py"))
        legacy = module_from_spec(spec)
        spec.loader.exec_module(legacy)
        legacy.install(system, edition)
        return
    extension = (extension or "int").lstrip(".")
    if not re.fullmatch(r"[A-Za-z0-9_]{1,16}", extension):
        raise ValueError("Invalid text extension.")
    source = edition / "System"
    languages = system / "Languages"
    target = languages / language
    if languages.is_dir() and any(p.name.casefold() == language.casefold() for p in languages.iterdir()):
        raise ValueError(f"Language already exists: {target}; move it out manually before importing.")
    if system.parent.resolve() == edition.resolve():
        raise ValueError("Use a separate original localized PC installation.")
    original_audio = locate(system.parent / "Sounds", "AllDialog.uax")
    if speech_file is None:
        speech_file = locate(edition / "Sounds", "AllDialog.uax", False) or locate(
            edition / "Sounds", f"AllDialog.{extension}_uax", False)
    if not speech_file or not speech_file.is_file():
        raise ValueError("Speech package not found; specify --speech-file.")
    if package_version(speech_file) != package_version(original_audio):
        raise ValueError("Speech package uses a different Unreal package version.")
    translated = {}
    for name in TEXT_FILES:
        text, keys = read_translation(locate(source, f"{name}.{extension}"), encoding)
        _, original = read_translation(locate(system, f"{name}.int"))
        if not original or len(keys & original) < max(1, len(original) // 2):
            raise ValueError(f"Too few matching original localization IDs in {name}.")
        translated[name] = text
    font = locate(source, f"SAPFont.{extension}", False) or locate(source, "SAPFont.int", False)
    if not font:
        font = locate(system, "SAPFont.int")
    languages.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=languages) as temp:
        pack = Path(temp) / "pack"
        (pack / "Text").mkdir(parents=True)
        (pack / "Voice").mkdir()
        for name, text in translated.items():
            (pack / "Text" / f"{name}.int").write_bytes(b"\xff\xfe" + text.encode("utf-16-le"))
        (pack / "Text/SAPFont.int").write_bytes(font.read_bytes().replace(b"TinyFontSizeSize=", b"TinyFontSize="))
        copy_optional(source, "Credits.txt", pack / "Text/Credits.txt")
        for name in TEXTURES:
            copy_optional(edition / "Textures", f"{name}.utx", pack / "Text" / f"{name}.utx")
        for name in CUTSCENES:
            copy_optional(source / "Cutscenes", f"{name}.int", pack / "Voice" / f"{name}.int")
        for suffix in ("", "512", "640", "1024"):
            name = f"FGMcommercial{suffix}.bik"
            copy_optional(edition / "Movies", name, pack / "Voice" / name)
        for name in ("Logo.bmp", "SafeLogo.bmp"):
            copy_optional(edition / "Help", name, pack / "Help" / name)
        shutil.copyfile(speech_file, pack / "Voice/AllDialog.uax")
        (pack / "pack-v1").touch()
        pack.rename(target)
    print(f"Imported {language}: {target}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("system", type=Path, help="English PC installation's System folder")
    parser.add_argument("edition", type=Path, help="Separate original localized PC game folder")
    parser.add_argument("language", help="Display name, e.g. French or German")
    parser.add_argument("--extension", help="Localization suffix (default: int)")
    parser.add_argument("--speech-file", type=Path, help="Override localized AllDialog package path")
    parser.add_argument("--encoding", default="utf-16", help="Source text encoding if no Unicode BOM")
    args = parser.parse_args()
    try:
        install(args.system.resolve(), args.edition.resolve(), args.language, args.extension, args.speech_file, args.encoding)
    except (OSError, ValueError, UnicodeError, LookupError) as error:
        parser.exit(1, f"Import refused: {error}\n")


if __name__ == "__main__":
    main()
