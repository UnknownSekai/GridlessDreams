from __future__ import annotations

import re
from pathlib import Path

import _catalog

PORTIONS = ("base", "extra")
PLATFORMS = ("android", "ios")

PLATFORM_KINDS = ("2d-assets", "3d-assets", "cri-assets")
SHARED_KINDS = (
    "Notations",
    "static-assets",
)
KINDS = PLATFORM_KINDS + SHARED_KINDS

SPLIT_GROUPS = {
    "2d-assets": {
        "posters_assets_posters",
    },
    "3d-assets": {
        "skins_assets_skins",
        "performanceanimations_assets_performanceanimations",
        "musicvideoanimations_assets_musicvideoanimations",
        "performanceassets_assets_performanceassets",
    },
    "cri-assets": {
        "cridata_remote_assets_criaddressables",
    },
}

CRI_CORE_PREFIXES = (
    "inst_",
    "music_",
    "musicpreview_",
    "resultvoice_",
    "clearvoice_",
    "profilevoice_",
    "level_",
    "staractvoice_",
    "photo_",
)

TUTORIAL_LABEL = "Tutorial"
TUTORIAL_MUSIC_IDS = (9999,)
TUTORIAL_EPISODE_IDS = (1000000, 1000001)

HOME_DISPLAY_CHARS = (101, 201, 301, 401)
THEATRE_SKIN = re.compile(r"^(pc_\d+_(00|001|01|04|101|601|602|603)|npc_.+)\.bundle$")


def _closure_keys(cat: _catalog.Catalog) -> list:
    keys = [TUTORIAL_LABEL]
    ids = tuple(str(i) for i in (TUTORIAL_MUSIC_IDS + TUTORIAL_EPISODE_IDS))
    tok = re.compile(r"(?:^|[/_])(%s)(?:[/_]|$)" % "|".join(map(re.escape, ids)))
    keys += [k for k in cat.string_keys() if tok.search(k)]
    return keys


def _skin_base_names(skins_dir: Path, closure: set[str]) -> set[str]:
    names = set(closure)
    if skins_dir.is_dir():
        pres = tuple(f"pc_{c}_" for c in HOME_DISPLAY_CHARS) + tuple(f"npc_{c}_" for c in HOME_DISPLAY_CHARS)
        for p in skins_dir.iterdir():
            if p.name.startswith(pres) or THEATRE_SKIN.match(p.name):
                names.add(p.name)
    return names


class Classifier:
    """decides base vs extra for one platform, using that platform's catalogs."""

    def __init__(self, assets_dir: Path, platform: str):
        self.platform = platform
        self.base_bundles: dict[str, set[str]] = {}
        for kind in PLATFORM_KINDS:
            cat_path = assets_dir / kind / platform / "catalog.json"
            if not cat_path.is_file():
                self.base_bundles[kind] = set()
                continue
            cat = _catalog.load(str(cat_path))
            closure = cat.bundles_for_keys(_closure_keys(cat))
            names = {b for b in closure}
            if kind == "3d-assets":
                names = _skin_base_names(assets_dir / kind / platform / "skins_assets_skins", names)
            self.base_bundles[kind] = names

    def is_base(self, arcname: str) -> bool:
        parts = arcname.split("/")
        kind = parts[0]
        if kind in SHARED_KINDS:
            return True
        if kind not in PLATFORM_KINDS:
            return True
        rel = parts[2:]
        if len(rel) <= 1:
            return True
        group, filename = rel[0], rel[-1]
        split = SPLIT_GROUPS.get(kind, set())
        if group in split:
            if group == "cridata_remote_assets_criaddressables" and filename.startswith(CRI_CORE_PREFIXES):
                return True
            return filename in self.base_bundles.get(kind, set())
        return True
