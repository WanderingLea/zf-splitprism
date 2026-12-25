"""Decode v7.11 to v7.17 SD traces. Read-only on the card. No third-party packages."""
import argparse
import csv
from collections import Counter
from pathlib import Path
import os
import string
import struct
import sys
import zlib

PACK = struct.Struct("<28I")
KINDS = ["", "start", "tick", "input", "config", "preferences", "end", "tick_error"]
STEPS = ["", "wait", "hide", "hold", "sample", "miss", "device_switch", "lock_check",
         "remap", "missing", "yield", "repair", "draw", "submit", "draw_error", "half_hide"]
CONTROLS = ["", "root", "mode", "zoom", "sensitivity", "summary", "display", "peaking",
            "position", "calibrate", "reset", "guard", "diagnostics", "half_hide", "sd_log",
            "pause", "details"]
INPUTS = ["", "activate", "change", "accept", "cancel", "focus", "blur", "text"]
PAUSES = ["none", "zoom_hold", "page", "focus_mode", "box", "sample", "render", "plane", "remap", "half_hide"]
MISSING = 0xffffffff


def name(table, index):
    return table[index] if index < len(table) else str(index)


def decode(words):
    (magic, seq, ms, kind, result, value, cfg, extra, scene, state, focus, rf, decision, boxes,
     grid, xy, sample, binding, best, pause, zoom, changes, hook, canvas, point, overlay,
     recovery, masks) = words
    if magic != 0x31315053 or not 0 < kind < len(KINDS):
        raise ValueError("invalid record signature or kind")
    d = dict(seq=seq, ms=ms, event=KINDS[kind], result=result, value=value, extra=extra)
    for i, key in enumerate("mode loupe_zoom sensitivity display peaking position guard pref_state".split()):
        d[key] = (cfg >> (4*i)) & 15
    d["half_hide"] = cfg >> 25 & 1
    d["guard"] &= 1
    if kind == 1 and result:
        d["module_version"] = f"{result//100}.{result%100}"
    if kind == 3:
        d.update(input=name(INPUTS, result), control=name(CONTROLS, value), new_value=extra)
    if kind == 6:
        d["stop"] = name(["", "manual", "limit", "shutdown"], value)
    if kind != 2:
        return d
    d.update(tick_ms=extra, step=name(STEPS, decision & 255), repair=decision >> 8 & 1, green=decision >> 9 & 1,
             acquire=decision >> 10, view=scene & 65535, view_state=scene >> 16 & 255,
             device={1: "LCD", 4: "EVF"}.get(scene >> 24, scene >> 24), app=state & 255,
             layout=state >> 8 & 255, page=state >> 16 & 255, contact=state >> 24,
             focus_mode=focus & 65535, selected=focus >> 16 & 1, clean=focus >> 17 & 1,
             held=focus >> 18 & 1, owner=focus >> 19 & 1, native_zoom=focus >> 20 & 3,
             eligible=focus >> 22 & 1, rf=rf, progress=best & 255, misses=best >> 8 & 255,
             seen=best >> 16, last_pause=name(PAUSES, pause >> 24), pause_app=pause >> 16 & 255,
             pause_layout=pause >> 8 & 255, pause_rf=pause & 255, zoom_phase=zoom & 255,
             zoom_result=zoom >> 8 & 255, pending=zoom >> 16 & 255, return_dev=zoom >> 24,
             starts=changes & 65535, ends=changes >> 16, hook_seq=hook, canvas_w=canvas & 65535,
             canvas_h=canvas >> 16, suppress=overlay >> 8 & 255, active_dev=overlay >> 16 & 255,
             active_target=overlay >> 24, samples=recovery & 255, losses=recovery >> 8 & 255,
             repairs=recovery >> 16 & 255, early=recovery >> 24, last_visible=masks & 31,
             last_enabled=masks >> 5 & 31, last_nav=masks >> 27)
    for i, key in enumerate("active yielded parked resume original_visible original_enabled gate_open".split()):
        d[key] = overlay >> i & 1
    if point:
        d.update(saved_x=(point-1) & 4095, saved_y=(point-1) >> 12)
    if boxes != MISSING:
        d.update(box_count=boxes & 65535, box_read=boxes >> 16 & 1, gate=boxes >> 17 & 3,
                 streak=boxes >> 24)
    if grid != MISSING:
        d.update(zip(("col", "row"), struct.unpack("<hh", struct.pack("<I", grid))))
    if xy != MISSING:
        d.update(x=xy & 65535, y=xy >> 16)
    if sample != MISSING:
        d.update(lv_width=sample & 65535, lv_step=sample >> 16 & 255, sample_ok=sample >> 24 & 1,
                 restored_point=sample >> 25 & 1, grid_estimate=sample >> 26 & 1)
    if binding != MISSING:
        d["playback_handoff"] = binding >> 29 & 1
        d.update(target=binding & 255, bound_dev=binding >> 8 & 255, bound_target=binding >> 16 & 255,
                 visible=binding >> 24 & 1, enabled=binding >> 25 & 1, switched=binding >> 26 & 1,
                 rebound=binding >> 27 & 1, same=binding >> 28 & 1)
    return d


def export(path, directory):
    if path.stat().st_size > 34 * 1024 * 1024:
        raise ValueError("file exceeds the supported session size")
    data = path.read_bytes()
    # Locate the first *valid* record even if the header was lost.
    def good(pos):
        return (pos+128 <= len(data) and zlib.crc32(data[pos:pos+124]) ==
                struct.unpack_from("<I", data, pos+124)[0])

    probe = data.find(b"SP13")
    while probe >= 0 and not good(probe):
        probe = data.find(b"SP13", probe+1)
    modern = probe >= 0
    magic, size = (b"SP13", 128) if modern else (b"SP11", 112)
    if not modern and not any(data[i:i+4] == magic for i in range(0, len(data), size)):
        raise ValueError("no valid Split prism record")
    columns = ["elapsed_ms", "gap_ms", "missing", "bad_bytes", "integrity", "session",
               "module_version", "playback_handoff", "coalesced", "vg_code", "vg_stage", "visible_after", "enabled_after",
               "vg_prior_low7", "upload_retry", "viewport_right", "viewport_bottom"]
    for kind in (2, 3, 6):
        columns += list(decode([0x31315053, 1, 0, kind] + [1]*24))
    columns = list(dict.fromkeys(columns))
    stats = Counter()
    previous = elapsed = last = offset = cursor = 0
    session = prior_state = None
    finished = False
    reason = "no end record"
    dest = directory / (path.stem + ".csv")
    timeline = directory / (path.stem + "-events.csv")
    directory.mkdir(exist_ok=True, parents=True)
    if timeline.exists():
        raise FileExistsError(timeline)
    keys = ("module_version", "playback_handoff", "device", "view", "contact", "green", "native_zoom", "step", "last_pause",
            "owner", "visible", "enabled", "enabled_after", "suppress", "gate", "repair", "vg_stage",
            "vg_prior_low7", "upload_retry", "viewport_right", "viewport_bottom")
    brief = ("seq", "elapsed_ms", "missing", "bad_bytes", "event", "input", "control",
             "new_value", "rf", "x", "y", "value", "vg_code", *keys)
    with dest.open("x", encoding="utf-8-sig", newline="") as out, timeline.open(
            "x", encoding="utf-8-sig", newline="") as events:
        writer = csv.DictWriter(out, fieldnames=columns)
        changes = csv.DictWriter(events, fieldnames=brief, extrasaction="ignore")
        writer.writeheader()
        changes.writeheader()
        while cursor+size <= len(data) and not finished:
            pos = data.find(magic, cursor)
            if pos < 0 or pos+size > len(data):
                break
            cursor = pos+1
            if modern and not good(pos):
                stats["bad_crc"] += 1
                continue
            words = PACK.unpack_from(data, pos)
            seq, ms, kind = words[1:4]
            if seq <= last or seq > (262144 if modern else 36000) or (seq == 1) != (kind == 1):
                continue
            if not modern:
                # No checksum on 7.11/12. Reject stale batches and implausible fields.
                if pos != (seq-1)*size or (kind == 2 and (
                        not 1 <= (words[12] & 255) <= 15 or words[9] >> 24 > 3 or
                        words[8] >> 24 > 4 or words[6] & 15 > 4 or words[4] != 0)):
                    continue
            gap = (ms-previous) & MISSING if last else 0
            if not modern and gap > 0x7fffffff:
                continue
            try:
                d = decode((0x31315053, *words[1:]))
            except ValueError:
                continue
            if modern:
                detail, sid, skipped = struct.unpack_from("<3I", data, pos+112)
                if session is None:
                    session = sid
                if sid != session:
                    continue
                d.update(session=f"{sid:06x}", coalesced=skipped)
                stats["coalesced"] += skipped
                if d.get("step")=="lock_check" and detail:
                    d.update(viewport_right=detail & 65535, viewport_bottom=detail >> 16)
                elif detail & (1 << 22):
                    if detail & (1 << 31):
                        d["vg_prior_low7"] = detail >> 24 & 127
                    if detail & (1 << 23):
                        d["upload_retry"] = 1
                    vg = ("none", "create", "upload", "draw", "destroy", "hud_create",
                          "hud_upload", "hud_draw", "hud_destroy", "setup")
                    d.update(vg_code=hex(detail & 65535), vg_stage=name(vg, detail >> 16 & 15),
                             visible_after=detail >> 20 & 1, enabled_after=detail >> 21 & 1)
            event = d["event"]
            elapsed += gap
            missing = seq-last-1
            d.update(elapsed_ms=elapsed, gap_ms=gap, missing=missing, bad_bytes=pos-offset,
                     integrity="crc32" if modern else "unchecked")
            stats["lost"] += missing
            stats["bad_bytes"] += pos-offset
            stats[d.get("step", event)] += 1
            writer.writerow(d)
            state = tuple(d.get(k) for k in keys)
            if state != prior_state or event != "tick" or missing or pos != offset or d["value"]:
                changes.writerow(d)
            prior_state = state
            previous, last, offset = ms, seq, pos+size
            cursor = offset
            if event == "end":
                finished, reason = True, d["stop"]
    stats["bad_bytes"] += len(data)-offset
    print(f"{path.name} -> {dest} | {elapsed} ms | {reason} | {dict(stats)}")
    return bool(finished and not stats["bad_bytes"] and not stats["lost"])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("paths", type=Path, nargs="*", help="log, card root or FENESTRA directory")
    parser.add_argument("-o", type=Path, default=Path(__file__).resolve().parents[1]/"build"/"traces")
    args = parser.parse_args()
    paths = args.paths
    if not paths and os.name == "nt":
        paths = [Path(letter + ":/FENESTRA") for letter in string.ascii_uppercase
                 if Path(letter + ":/FENESTRA/zf-splitprism.wlm").is_file()]
    logs = []
    for p in paths:
        if p.is_file():
            logs.append(p)
        else:
            root = p/"FENESTRA" if (p/"FENESTRA").is_dir() else p
            logs.extend(sorted(root.glob("sp??????.log")))
    if not logs:
        parser.error("no matching spXXXXXX.log files found")
    success = True
    for path in dict.fromkeys(logs):
        try:
            success &= export(path, args.o)
        except (OSError, ValueError) as exc:
            print(f"{path}: {exc}", file=sys.stderr)
            success = False
    return 0 if success else 1


if __name__ == "__main__":
    sys.exit(main())
