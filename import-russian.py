#!/usr/bin/env python3
"""Build a private language pack from the two supported PC releases."""
import hashlib
import mmap
import shutil
import sys
import tempfile
from contextlib import contextmanager
from pathlib import Path


@contextmanager
def sounds(path, digest):
    with path.open('rb') as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as data:
        if hashlib.sha256(data).hexdigest() != digest:
            raise ValueError(f'Unsupported speech package: {path}')
        yield data


def help_images(pack, ru):
    if (pack / 'Help').exists():
        return
    with tempfile.TemporaryDirectory(dir=pack) as tmp:
        folder = Path(tmp) / 'Help'
        folder.mkdir()
        for name in ('Logo.bmp', 'SafeLogo.bmp'):
            shutil.copyfile(ru / 'Help' / name, folder / name)
        folder.rename(pack / 'Help')


def install(system, ru):
    legacy = system / 'Russian'
    target = system / 'Languages' / 'Russian'
    target.parent.mkdir(exist_ok=True)
    if (legacy / 'pack-v1').is_file():
        if target.exists():
            raise ValueError(f'Both {legacy} and {target} exist; refusing to merge')
        if ru:
            help_images(legacy, ru)
        legacy.rename(target)
    if target.exists():
        if not (target / 'pack-v1').is_file():
            raise ValueError(f'Refusing to overwrite {target}')
        if ru:
            help_images(target, ru)
        print(f'Using existing pack: {target}')
        return
    if not ru:
        raise ValueError('Specify the Russian game directory for a new import')
    with tempfile.TemporaryDirectory(dir=system) as tmp:
        pack = Path(tmp) / 'Russian'
        text, voice = pack / 'Text', pack / 'Voice'
        text.mkdir(parents=True)
        voice.mkdir()
        for name in ('HpMenu', 'HpDialog', 'BumpDialog'):
            src = ru / 'System' / (name + '.Rus')
            if '[All]' not in src.read_text('utf-16'):
                raise ValueError(f'Invalid translation: {src}')
            shutil.copyfile(src, text / (name + '.int'))
        shutil.copyfile(ru / 'System/Credits.txt', text / 'Credits.txt')
        font = (ru / 'System/SAPFont.rus').read_bytes().replace(b'TinyFontSizeSize=', b'TinyFontSize=')
        (text / 'SAPFont.int').write_bytes(font)
        for name in ('10_Castle_Siege_Tex', '1_Shreks_Swamp_Tex', '3_The_Hunt_Tex',
                     '4_FGM_PIB_Tex', '6_Hamlet_Tex', 'EnvAnimsTx', 'FGM_Potion_Menu',
                     'SH_Fonts', 'SH_Hud', 'SH_Menu', 'Shrek2_Univ_Tex', 'storybookanimTX'):
            shutil.copy(ru / 'Textures' / (name + '.utx'), text)
        for name in ('FGM_Intro', 'HamletEndFarmHouse', 'Hunt_FoodSigns1',
                     'Hunt_GiantPumpkin', 'Hunt_Peasant_Intro'):
            shutil.copy(ru / 'System/Cutscenes' / (name + '.int'), voice)
        for suffix in ('', '512', '640', '1024'):
            shutil.copy(ru / 'Movies' / f'FGMcommercial{suffix}.bik', voice)
        # The ASI loads by name in a separate package namespace.
        with sounds(ru / 'Sounds/AllDialog.Rus_uax',
                    '064bc1acc0488da05229d074a1ead58c803af5652666dd4fe0d18cae63a2fc16') as audio, \
             (voice / 'AllDialog.uax').open('wb') as out:
            out.write(audio)
        help_images(pack, ru)
        (pack / 'pack-v1').touch()
        pack.rename(target)
    print(f'Imported Russian text and voices: {target}')


if __name__ == '__main__':
    try:
        install(Path(sys.argv[1]).resolve(), Path(sys.argv[2]) if len(sys.argv)>2 else None)
    except (OSError, ValueError) as error:
        sys.exit(str(error))
