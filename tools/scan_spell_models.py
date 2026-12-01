import argparse
import collections
import csv
import math
import os
import struct
import sys
import tempfile

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from extract_client_tables import TABLE_FOLDER, ArchiveError, ClientArchives, table_shape

DESCRIPTION = ("List the models the spells of a 3.3.5 client draw, one CSV row per model file with the spells that "
               "use it and what the model holds (emitters, ribbons, additive geometry, bounds), read from the client's "
               "MPQ archives in the client's own archive order.")
DEFAULT_OUTPUT = os.path.join(tempfile.gettempdir(), "spell_models.csv")
TOP_COUNT = 30
EXAMPLE_COUNT = 5
SPELL_FOLDER = "spells\\"

DBC_HEADER_SIZE = 20
SPELL_COLUMNS = 234
SPELL_VISUAL_COLUMNS = (131, 132)
SPELL_NAME_COLUMN = 136
SPELL_RANK_COLUMN = 153
VISUAL_COLUMNS = 32
VISUAL_KIT_SLOTS = (("precast", 1), ("cast", 2), ("impact", 3), ("state", 4), ("state done", 5), ("channel", 6),
                    ("caster impact", 14), ("target impact", 15), ("missile targeting", 22),
                    ("instant area", 23), ("impact area", 24), ("persistent area", 25))
VISUAL_MISSILE_MODEL = 8
KIT_COLUMNS = 38
KIT_EFFECT_SLOTS = (("head", 3), ("chest", 4), ("base", 5), ("left hand", 6), ("right hand", 7), ("breath", 8),
                    ("left weapon", 9), ("right weapon", 10), ("special", 11), ("special", 12), ("special", 13),
                    ("world", 14))
EFFECT_NAME_COLUMNS = 7
EFFECT_FILE_COLUMN = 2
MODEL_ATTACH_COLUMNS = 10
MODEL_ATTACH_KIT = 1
MODEL_ATTACH_EFFECT = 2
MODEL_ATTACH_POINT = 3

M2_MAGIC = b"MD20"
M2_WOTLK_VERSION = 264
M2_HEADER_SIZE = 0x130
M2_SEQUENCES = 0x1C
M2_VERTICES = 0x3C
M2_MATERIALS = 0x70
M2_BOUNDING_BOX = 0xA0
M2_BOUNDING_RADIUS = 0xB8
M2_RIBBONS = 0x120
M2_PARTICLES = 0x128
M2_MATERIAL_SIZE = 4
M2_MATERIAL_BLEND = 2
M2_PARTICLE_SIZE = 0x1DC
M2_PARTICLE_BLEND = 0x28
M2_ADDITIVE_BLENDS = (3, 4)
SKIN_MAGIC = b"SKIN"
SKIN_INDICES = 0x0C
SKIN_SECTIONS = 0x1C
SKIN_BATCHES = 0x24
SKIN_SECTION_SIZE = 0x30
SKIN_SECTION_INDEX_COUNT = 0x0A
SKIN_SECTION_RADIUS = 0x2C
SKIN_BATCH_SIZE = 0x18
SKIN_BATCH_SECTION = 0x04
SKIN_BATCH_MATERIAL = 0x0A

CSV_FIELDS = ("model", "in_spell_folder", "spells", "spell_names", "examples", "uses", "read", "particle_emitters",
              "additive_particle_emitters", "ribbon_emitters", "vertices", "triangles", "additive_batches",
              "additive_section_radius", "additive_materials", "materials", "has_geometry", "animations",
              "box_extent", "bounding_radius")


class Table:
    def __init__(self, name, data, columns):
        shape = table_shape(data) if data else None
        if shape is None:
            raise SystemExit("%s is missing or not a WDBC table" % name)
        records, record_size = shape
        if record_size != columns * 4:
            raise SystemExit("%s has %d-byte records, not the %d columns of 3.3.5; stopping"
                             % (name, record_size, columns))
        self.name = name
        self.data = data
        self.records = records
        self.record_size = record_size
        self.strings_start = DBC_HEADER_SIZE + records * record_size

    def row(self, index):
        start = DBC_HEADER_SIZE + index * self.record_size
        return struct.unpack_from("<%dI" % (self.record_size // 4), self.data, start)

    def rows(self):
        return (self.row(index) for index in range(self.records))

    def by_id(self):
        return {row[0]: row for row in self.rows()}

    def string(self, offset):
        start = self.strings_start + offset
        end = self.data.find(b"\0", start)
        return self.data[start:end].decode("utf-8", "replace")


def first_copy(client, path):
    for _, _, archive in client.archives:
        try:
            if archive.deletes(path):
                return None
            data = archive.read(path)
        except (ArchiveError, struct.error, OSError, ValueError):
            continue
        if data is not None:
            return data
    return None


def load_table(client, name, columns):
    return Table(name, first_copy(client, TABLE_FOLDER + "\\" + name), columns)


def model_path(file_name):
    path = file_name.replace("/", "\\").strip()
    stem, extension = os.path.splitext(path)
    if extension.lower() in (".mdx", ".mdl"):
        return stem + ".m2"
    return path


def kit_models(kits, effect_names, attachments):
    models = collections.defaultdict(set)
    for kit_id, kit in kits.items():
        for kind, column in KIT_EFFECT_SLOTS:
            if kit[column] in effect_names:
                models[kit_id].add((effect_names[kit[column]], kind))
    for attach in attachments:
        effect = attach[MODEL_ATTACH_EFFECT]
        if attach[MODEL_ATTACH_KIT] in kits and effect in effect_names:
            models[attach[MODEL_ATTACH_KIT]].add((effect_names[effect], "attach %d" % attach[MODEL_ATTACH_POINT]))
    return models


def visual_models(visuals, kits, models_of_kit, effect_names):
    models = collections.defaultdict(set)
    for visual_id, visual in visuals.items():
        for slot, column in VISUAL_KIT_SLOTS:
            if visual[column] in kits:
                for path, kind in models_of_kit.get(visual[column], ()):
                    models[visual_id].add((path, "%s: %s" % (slot, kind)))
        if visual[VISUAL_MISSILE_MODEL] in effect_names:
            models[visual_id].add((effect_names[visual[VISUAL_MISSILE_MODEL]], "missile"))
    return models


def spell_models(client):
    spells = load_table(client, "Spell.dbc", SPELL_COLUMNS)
    visuals = load_table(client, "SpellVisual.dbc", VISUAL_COLUMNS).by_id()
    kits = load_table(client, "SpellVisualKit.dbc", KIT_COLUMNS).by_id()
    effects = load_table(client, "SpellVisualEffectName.dbc", EFFECT_NAME_COLUMNS)
    effect_names = {row[0]: model_path(effects.string(row[EFFECT_FILE_COLUMN])) for row in effects.rows()}
    effect_names = {key: path for key, path in effect_names.items() if path}
    attachments = list(load_table(client, "SpellVisualKitModelAttach.dbc", MODEL_ATTACH_COLUMNS).rows())
    models_of_visual = visual_models(visuals, kits, kit_models(kits, effect_names, attachments), effect_names)
    usage = collections.defaultdict(lambda: {"spells": {}, "uses": set()})
    for row in spells.rows():
        name = spells.string(row[SPELL_NAME_COLUMN])
        rank = spells.string(row[SPELL_RANK_COLUMN])
        for column in SPELL_VISUAL_COLUMNS:
            for path, use in models_of_visual.get(row[column], ()):
                entry = usage[path.lower()]
                entry["path"] = path
                entry["spells"][row[0]] = name + (" (%s)" % rank if rank else "")
                entry["uses"].add(use)
    return usage, spells.records


def array_at(data, offset):
    return struct.unpack_from("<2I", data, offset)


def fits(data, count, offset, size):
    return offset + count * size <= len(data)


def additive_particles(data):
    count, offset = array_at(data, M2_PARTICLES)
    if not fits(data, count, offset, M2_PARTICLE_SIZE):
        return None
    return sum(1 for index in range(count)
               if data[offset + index * M2_PARTICLE_SIZE + M2_PARTICLE_BLEND] in M2_ADDITIVE_BLENDS)


def material_blends(data):
    count, offset = array_at(data, M2_MATERIALS)
    if not fits(data, count, offset, M2_MATERIAL_SIZE):
        return []
    return [struct.unpack_from("<H", data, offset + index * M2_MATERIAL_SIZE + M2_MATERIAL_BLEND)[0]
            for index in range(count)]


def skin_facts(skin, blends):
    facts = {"triangles": 0, "additive_batches": 0, "additive_section_radius": 0.0}
    if not skin or skin[:4] != SKIN_MAGIC:
        return facts
    facts["triangles"] = array_at(skin, SKIN_INDICES)[0] // 3
    section_count, section_offset = array_at(skin, SKIN_SECTIONS)
    batch_count, batch_offset = array_at(skin, SKIN_BATCHES)
    if not fits(skin, section_count, section_offset, SKIN_SECTION_SIZE) or \
            not fits(skin, batch_count, batch_offset, SKIN_BATCH_SIZE):
        return facts
    for index in range(batch_count):
        section, _, material = struct.unpack_from("<3H", skin, batch_offset + index * SKIN_BATCH_SIZE
                                                  + SKIN_BATCH_SECTION)
        if material >= len(blends) or blends[material] not in M2_ADDITIVE_BLENDS or section >= section_count:
            continue
        place = section_offset + section * SKIN_SECTION_SIZE
        if not struct.unpack_from("<H", skin, place + SKIN_SECTION_INDEX_COUNT)[0]:
            continue
        facts["additive_batches"] += 1
        radius = struct.unpack_from("<f", skin, place + SKIN_SECTION_RADIUS)[0]
        if math.isfinite(radius):
            facts["additive_section_radius"] = max(facts["additive_section_radius"], radius)
    return facts


def model_facts(client, path):
    data = first_copy(client, path)
    if data is None:
        return {"read": "missing"}
    if len(data) < M2_HEADER_SIZE or data[:4] != M2_MAGIC:
        return {"read": "not an MD20 model"}
    version = struct.unpack_from("<I", data, 4)[0]
    if version != M2_WOTLK_VERSION:
        return {"read": "version %d" % version}
    box = struct.unpack_from("<6f", data, M2_BOUNDING_BOX)
    half = [(box[axis + 3] - box[axis]) * 0.5 for axis in range(3)]
    blends = material_blends(data)
    facts = {
        "read": "ok",
        "particle_emitters": array_at(data, M2_PARTICLES)[0],
        "additive_particle_emitters": additive_particles(data),
        "ribbon_emitters": array_at(data, M2_RIBBONS)[0],
        "vertices": array_at(data, M2_VERTICES)[0],
        "animations": array_at(data, M2_SEQUENCES)[0],
        "materials": len(blends),
        "additive_materials": sum(1 for blend in blends if blend in M2_ADDITIVE_BLENDS),
        "box_extent": round(math.sqrt(sum(value * value for value in half)), 3),
        "bounding_radius": round(struct.unpack_from("<f", data, M2_BOUNDING_RADIUS)[0], 3),
    }
    facts.update(skin_facts(first_copy(client, os.path.splitext(path)[0] + "00.skin"), blends))
    facts["additive_section_radius"] = round(facts["additive_section_radius"], 3)
    facts["has_geometry"] = int(facts["vertices"] > 0 and facts["triangles"] > 0)
    return facts


def row_of(entry, facts):
    spells = entry["spells"]
    names = collections.Counter(spells.values())
    examples = sorted(spells.items())[:EXAMPLE_COUNT]
    row = {
        "model": entry["path"],
        "in_spell_folder": int(entry["path"].lower().startswith(SPELL_FOLDER)),
        "spells": len(spells),
        "spell_names": len({name.split(" (")[0] for name in names}),
        "examples": "; ".join("%s #%d" % (name, spell_id) for spell_id, name in examples),
        "uses": "; ".join(sorted(entry["uses"])),
    }
    row.update(facts)
    return row


def is_glowless(row):
    return row["read"] == "ok" and not row["particle_emitters"] and not row["ribbon_emitters"] and \
        not row["additive_batches"]


def is_empty(row):
    return row["read"] == "ok" and not row["has_geometry"]


def print_group(title, rows):
    print("%s: %d models" % (title, len(rows)))
    for row in sorted(rows, key=lambda item: (-item["spell_names"], item["model"].lower()))[:TOP_COUNT]:
        print("  %4d names %5d spells  %s  e.g. %s" % (row["spell_names"], row["spells"], row["model"],
                                                       row["examples"][:90]))


def summarise(rows, spell_count):
    reads = collections.Counter(row["read"] for row in rows)
    print("%d spells, %d distinct models; read: %s" % (spell_count, len(rows),
                                                       ", ".join("%s %d" % item for item in reads.most_common())))
    print("outside the Spells folder (the DLL ignores their glow): %d"
          % sum(1 for row in rows if not row["in_spell_folder"]))
    print_group("no particle emitters, no ribbons, no additive batch", [row for row in rows if is_glowless(row)])
    print_group("no geometry at all", [row for row in rows if is_empty(row)])


def main():
    parser = argparse.ArgumentParser(description=DESCRIPTION)
    parser.add_argument("client", help="the client folder, the one that holds Data")
    parser.add_argument("--output", default=DEFAULT_OUTPUT, help="CSV to write (default: %s)" % DEFAULT_OUTPUT)
    parser.add_argument("--locale", help="the locale folder in Data (default: the one with a locale archive)")
    arguments = parser.parse_args()
    client = ClientArchives(arguments.client, arguments.locale)
    for _, name, reason in client.unreadable:
        print("unreadable: %s: %s" % (name, reason))
    usage, spell_count = spell_models(client)
    rows = [row_of(entry, model_facts(client, entry["path"])) for entry in usage.values()]
    client.close()
    rows.sort(key=lambda row: (-row["spell_names"], row["model"].lower()))
    with open(arguments.output, "w", newline="", encoding="utf-8") as handle:
        writer = csv.DictWriter(handle, fieldnames=CSV_FIELDS, restval="")
        writer.writeheader()
        writer.writerows(rows)
    print("wrote %s" % arguments.output)
    summarise(rows, spell_count)
    return 0


if __name__ == "__main__":
    sys.exit(main())
