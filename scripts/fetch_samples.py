#!/usr/bin/env python3
"""
Downloads curated CC0-1.0 Symphonic Orchestra Percussion & Mallets WAV samples from:
- Versilian Community Sample Library (sgossner/VCSL) — CC0-1.0 Universal (Public Domain)

Trims trailing digital silence below -65 dB (preserving natural acoustic resonance
up to max_dur seconds with a smooth fade-out) and encodes to lossless 16-bit / 44.1 kHz
FLAC files inside assets/samples/ so the entire VST3 plugin is 100% self-contained.
"""

import os
import subprocess
import sys
import tempfile
import urllib.parse
import urllib.request
from concurrent.futures import ThreadPoolExecutor, as_completed

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT_DIR = os.path.join(ROOT, "assets", "samples")

VCSL_BASE = "https://raw.githubusercontent.com/sgossner/VCSL/master/"

# Tuple: (output_flac_name, source_url, max_duration_seconds)
SAMPLES = [
    # =========================================================================
    # 1. TIMPANI (VCSL Timpani 1 — 5 drums: F#2, B2, C#3, E3, G3 + Rolls)
    # =========================================================================
    ("timp1_hit_v1_rr1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani1_Hit_v2_rr1_Sum.wav", 3.5),
    ("timp1_hit_v1_rr2.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani1_Hit_v2_rr2_Sum.wav", 3.5),
    ("timp1_hit_v2_rr1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani1_Hit_v3_rr3_Sum.wav", 3.8),
    ("timp1_hit_v2_rr2.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani1_Hit_v3_rr4_Sum.wav", 3.8),
    ("timp1_hit_v3_rr1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani1_Hit_v4_rr1_Sum.wav", 4.0),
    ("timp1_hit_v3_rr2.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani1_Hit_v4_rr2_Sum.wav", 4.0),

    ("timp2_hit_v1_rr1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani2_Hit_v2_rr1_Sum.wav", 3.5),
    ("timp2_hit_v1_rr2.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani2_Hit_v2_rr2_Sum.wav", 3.5),
    ("timp2_hit_v2_rr1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani2_Hit_v3_rr1_Sum.wav", 3.8),
    ("timp2_hit_v2_rr2.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani2_Hit_v3_rr2_Sum.wav", 3.8),
    ("timp2_hit_v3_rr1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani2_Hit_v4_rr1_Sum.wav", 4.0),
    ("timp2_hit_v3_rr2.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani2_Hit_v4_rr2_Sum.wav", 4.0),

    ("timp3_hit_v1_rr1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani3_Hit_v2_rr1_Sum.wav", 3.5),
    ("timp3_hit_v1_rr2.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani3_Hit_v2_rr2_Sum.wav", 3.5),
    ("timp3_hit_v2_rr1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani3_Hit_v3_rr1_Sum.wav", 3.8),
    ("timp3_hit_v2_rr2.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani3_Hit_v3_rr2_Sum.wav", 3.8),
    ("timp3_hit_v3_rr1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani3_Hit_v4_rr1_Sum.wav", 4.0),
    ("timp3_hit_v3_rr2.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani3_Hit_v4_rr2_Sum.wav", 4.0),

    ("timp4_hit_v1_rr1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani4_Hit_v2_rr1_Sum.wav", 3.5),
    ("timp4_hit_v1_rr2.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani4_Hit_v2_rr2_Sum.wav", 3.5),
    ("timp4_hit_v2_rr1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani4_Hit_v3_rr1_Sum.wav", 3.8),
    ("timp4_hit_v2_rr2.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani4_Hit_v3_rr2_Sum.wav", 3.8),
    ("timp4_hit_v3_rr1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani4_Hit_v4_rr1_Sum.wav", 4.0),
    ("timp4_hit_v3_rr2.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani4_Hit_v4_rr2_Sum.wav", 4.0),

    ("timp5_hit_v1_rr1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani5_Hit_v2_rr1_Sum.wav", 3.5),
    ("timp5_hit_v1_rr2.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani5_Hit_v2_rr2_Sum.wav", 3.5),
    ("timp5_hit_v2_rr1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani5_Hit_v3_rr1_Sum.wav", 3.8),
    ("timp5_hit_v2_rr2.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani5_Hit_v3_rr2_Sum.wav", 3.8),
    ("timp5_hit_v3_rr1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani5_Hit_v4_rr1_Sum.wav", 4.0),
    ("timp5_hit_v3_rr2.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Hit/Timpani5_Hit_v4_rr2_Sum.wav", 4.0),

    ("timp1_roll_v1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Roll/Timpani1_Roll_v3_rr1_Sum.wav", 4.5),
    ("timp1_roll_v2.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Roll/Timpani1_Roll_v5_rr1_Sum.wav", 4.5),
    ("timp2_roll_v1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Roll/Timpani2_Roll_v3_rr1_Sum.wav", 4.5),
    ("timp2_roll_v2.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Roll/Timpani2_Roll_v5_rr1_Sum.wav", 4.5),
    ("timp3_roll_v1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Roll/Timpani3_Roll_v3_rr1_Sum.wav", 4.5),
    ("timp3_roll_v2.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Roll/Timpani3_Roll_v5_rr1_Sum.wav", 4.5),
    ("timp4_roll_v1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Roll/Timpani4_Roll_v3_rr1_Sum.wav", 4.5),
    ("timp4_roll_v2.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Roll/Timpani4_Roll_v5_rr1_Sum.wav", 4.5),
    ("timp5_roll_v1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Roll/Timpani5_Roll_v2_rr1_Sum.wav", 4.5),
    ("timp5_roll_v2.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Timpani 1/Roll/Timpani5_Roll_v4_rr1_Sum.wav", 4.5),

    # =========================================================================
    # 2. XYLOPHONE — Hard & Medium Mallets (G3 .. C7, 2 velocity layers)
    # =========================================================================
    ("xylo_hard_G3_pp.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Hard Mallets/Xylo_Hard_G3_pp_01_far.wav", 2.0),
    ("xylo_hard_G3_ff.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Hard Mallets/Xylo_Hard_G3_ff_01_far.wav", 2.0),
    ("xylo_hard_C4_pp.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Hard Mallets/Xylo_Hard_C4_pp_01_far.wav", 2.0),
    ("xylo_hard_C4_ff.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Hard Mallets/Xylo_Hard_C4_ff_01_far.wav", 2.0),
    ("xylo_hard_G4_pp.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Hard Mallets/Xylo_Hard_G4_pp_01_far.wav", 2.0),
    ("xylo_hard_G4_ff.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Hard Mallets/Xylo_Hard_G4_ff_01_far.wav", 2.0),
    ("xylo_hard_C5_pp.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Hard Mallets/Xylo_Hard_C5_pp_01_far.wav", 1.8),
    ("xylo_hard_C5_ff.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Hard Mallets/Xylo_Hard_C5_ff_01_far.wav", 1.8),
    ("xylo_hard_G5_pp.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Hard Mallets/Xylo_Hard_G5_pp_01_far.wav", 1.8),
    ("xylo_hard_G5_ff.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Hard Mallets/Xylo_Hard_G5_ff_01_far.wav", 1.8),
    ("xylo_hard_C6_pp.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Hard Mallets/Xylo_Hard_C6_pp_01_far.wav", 1.5),
    ("xylo_hard_C6_ff.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Hard Mallets/Xylo_Hard_C6_ff_01_far.wav", 1.5),
    ("xylo_hard_G6_pp.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Hard Mallets/Xylo_Hard_G6_pp_01_far.wav", 1.5),
    ("xylo_hard_G6_ff.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Hard Mallets/Xylo_Hard_G6_ff_01_far.wav", 1.5),
    ("xylo_hard_C7_pp.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Hard Mallets/Xylo_Hard_C7_pp_01_far.wav", 1.5),
    ("xylo_hard_C7_ff.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Hard Mallets/Xylo_Hard_C7_ff_01_far.wav", 1.5),

    ("xylo_med_G3_pp.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Medium Mallets/Xylo_Medium_G3_pp_01_far.wav", 2.0),
    ("xylo_med_G3_ff.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Medium Mallets/Xylo_Medium_G3_ff_01_far.wav", 2.0),
    ("xylo_med_C4_pp.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Medium Mallets/Xylo_Medium_C4_pp_01_far.wav", 2.0),
    ("xylo_med_C4_ff.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Medium Mallets/Xylo_Medium_C4_ff_01_far.wav", 2.0),
    ("xylo_med_G4_pp.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Medium Mallets/Xylo_Medium_G4_pp_01_far.wav", 2.0),
    ("xylo_med_G4_ff.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Medium Mallets/Xylo_Medium_G4_ff_01_far.wav", 2.0),
    ("xylo_med_C5_pp.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Medium Mallets/Xylo_Medium_C5_pp_01_far.wav", 1.8),
    ("xylo_med_C5_ff.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Medium Mallets/Xylo_Medium_C5_ff_01_far.wav", 1.8),
    ("xylo_med_G5_pp.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Medium Mallets/Xylo_Medium_G5_pp_01_far.wav", 1.8),
    ("xylo_med_G5_ff.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Medium Mallets/Xylo_Medium_G5_ff_01_far.wav", 1.8),
    ("xylo_med_C6_pp.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Medium Mallets/Xylo_Medium_C6_pp_01_far.wav", 1.5),
    ("xylo_med_C6_ff.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Medium Mallets/Xylo_Medium_C6_ff_01_far.wav", 1.5),
    ("xylo_med_G6_pp.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Medium Mallets/Xylo_Medium_G6_pp_01_far.wav", 1.5),
    ("xylo_med_G6_ff.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Medium Mallets/Xylo_Medium_G6_ff_01_far.wav", 1.5),
    ("xylo_med_C7_pp.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Medium Mallets/Xylo_Medium_C7_pp_01_far.wav", 1.5),
    ("xylo_med_C7_ff.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Xylophone/Medium Mallets/Xylo_Medium_C7_ff_01_far.wav", 1.5),

    # =========================================================================
    # 3. MARIMBA (F1 .. C6, 3 velocity layers)
    # =========================================================================
    ("marimba_F1_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_F1_soft_01.wav", 3.5),
    ("marimba_F1_med.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_F1_med_01.wav", 3.5),
    ("marimba_F1_loud.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_F1_loud_01.wav", 3.5),
    ("marimba_C2_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_C2_soft_01.wav", 3.5),
    ("marimba_C2_med.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_C2_med_01.wav", 3.5),
    ("marimba_C2_loud.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_C2_loud_01.wav", 3.5),
    ("marimba_G2_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_G2_soft_01.wav", 3.2),
    ("marimba_G2_med.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_G2_med_01.wav", 3.2),
    ("marimba_G2_loud.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_G2_loud_01.wav", 3.2),
    ("marimba_B2_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_B2_soft_01.wav", 3.0),
    ("marimba_B2_med.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_B2_med_01.wav", 3.0),
    ("marimba_B2_loud.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_B2_loud_01.wav", 3.0),
    ("marimba_F3_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_F3_soft_01.wav", 2.8),
    ("marimba_F3_med.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_F3_med_01.wav", 2.8),
    ("marimba_F3_loud.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_F3_loud_01.wav", 2.8),
    ("marimba_C4_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_C4_soft_01.wav", 2.5),
    ("marimba_C4_med.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_C4_med_01.wav", 2.5),
    ("marimba_C4_loud.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_C4_loud_01.wav", 2.5),
    ("marimba_G4_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_G4_soft_01.wav", 2.2),
    ("marimba_G4_med.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_G4_med_01.wav", 2.2),
    ("marimba_G4_loud.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_G4_loud_01.wav", 2.2),
    ("marimba_B4_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_B4_soft_01.wav", 2.0),
    ("marimba_B4_med.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_B4_med_01.wav", 2.0),
    ("marimba_B4_loud.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_B4_loud_01.wav", 2.0),
    ("marimba_F5_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_F5_soft_01.wav", 1.8),
    ("marimba_F5_med.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_F5_med_01.wav", 1.8),
    ("marimba_F5_loud.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_F5_loud_01.wav", 1.8),
    ("marimba_C6_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_C6_soft_01.wav", 1.6),
    ("marimba_C6_med.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_C6_med_01.wav", 1.6),
    ("marimba_C6_loud.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Marimba/Marimba_hit_Outrigger_C6_loud_01.wav", 1.6),

    # =========================================================================
    # 4. GLOCKENSPIEL (G4 .. C7, 3 velocity layers)
    # =========================================================================
    ("glock_G4_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Glockenspiel/glock_soft_G4_01.wav", 3.5),
    ("glock_G4_med.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Glockenspiel/glock_medium_G4_01.wav", 3.5),
    ("glock_G4_loud.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Glockenspiel/glock_loud_G4_01.wav", 3.5),
    ("glock_C5_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Glockenspiel/glock_soft_C5_02.wav", 3.5),
    ("glock_C5_med.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Glockenspiel/glock_medium_C5_01.wav", 3.5),
    ("glock_C5_loud.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Glockenspiel/glock_loud_C5_01.wav", 3.5),
    ("glock_G5_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Glockenspiel/glock_soft_G5_01.wav", 3.2),
    ("glock_G5_med.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Glockenspiel/glock_medium_G5_01.wav", 3.2),
    ("glock_G5_loud.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Glockenspiel/glock_loud_G5_01.wav", 3.2),
    ("glock_C6_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Glockenspiel/glock_soft_C6_01.wav", 3.0),
    ("glock_C6_med.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Glockenspiel/glock_medium_C6_01.wav", 3.0),
    ("glock_C6_loud.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Glockenspiel/glock_loud_C6_01.wav", 3.0),
    ("glock_G6_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Glockenspiel/glock_soft_G6_01.wav", 2.8),
    ("glock_G6_med.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Glockenspiel/glock_medium_G6_01.wav", 2.8),
    ("glock_Gs6_loud.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Glockenspiel/glock_loud_G#6_01.wav", 2.8),
    ("glock_C7_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Glockenspiel/glock_soft_C7_03.wav", 2.5),
    ("glock_C7_med.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Glockenspiel/glock_medium_C7_01.wav", 2.5),
    ("glock_C7_loud.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Glockenspiel/glock_loud_C7_01.wav", 2.5),

    # =========================================================================
    # 5. VIBRAPHONE (F2 .. E5, Soft & Hard Mallets velocity layers)
    # =========================================================================
    ("vibes_F2_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Vibraphone/Soft Mallets/Vibes_soft_F2_v1_rr1_Main.wav", 4.5),
    ("vibes_F2_hard.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Vibraphone/Hard Mallets/Vibes_hard_F2_v3_rr1_Main.wav", 4.5),
    ("vibes_A2_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Vibraphone/Soft Mallets/Vibes_soft_A2_v1_rr1_Main.wav", 4.5),
    ("vibes_A2_hard.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Vibraphone/Hard Mallets/Vibes_hard_A2_v3_rr1_Main.wav", 4.5),
    ("vibes_C3_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Vibraphone/Soft Mallets/Vibes_soft_C3_v1_rr2_Main.wav", 4.2),
    ("vibes_C3_hard.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Vibraphone/Hard Mallets/Vibes_hard_C3_v3_rr1_Main.wav", 4.2),
    ("vibes_E3_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Vibraphone/Soft Mallets/Vibes_soft_E3_v1_rr2_Main.wav", 4.0),
    ("vibes_E3_hard.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Vibraphone/Hard Mallets/Vibes_hard_E3_v3_rr1_Main.wav", 4.0),
    ("vibes_G3_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Vibraphone/Soft Mallets/Vibes_soft_G3_v1_rr1_Main.wav", 4.0),
    ("vibes_G3_hard.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Vibraphone/Hard Mallets/Vibes_hard_G3_v3_rr1_Main.wav", 4.0),
    ("vibes_B3_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Vibraphone/Soft Mallets/Vibes_soft_B3_v1_rr1_Main.wav", 3.8),
    ("vibes_B3_hard.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Vibraphone/Hard Mallets/Vibes_hard_B3_v3_rr1_Main.wav", 3.8),
    ("vibes_D4_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Vibraphone/Soft Mallets/Vibes_soft_D4_v1_rr1_Main.wav", 3.5),
    ("vibes_D4_hard.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Vibraphone/Hard Mallets/Vibes_hard_D4_v3_rr1_Main.wav", 3.5),
    ("vibes_F4_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Vibraphone/Soft Mallets/Vibes_soft_F4_v1_rr1_Main.wav", 3.5),
    ("vibes_F4_hard.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Vibraphone/Hard Mallets/Vibes_hard_F4_v3_rr1_Main.wav", 3.5),
    ("vibes_A4_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Vibraphone/Soft Mallets/Vibes_soft_A4_v1_rr1_Main.wav", 3.2),
    ("vibes_A4_hard.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Vibraphone/Hard Mallets/Vibes_hard_A4_v3_rr1_Main.wav", 3.2),
    ("vibes_C5_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Vibraphone/Soft Mallets/Vibes_soft_C5_v1_rr1_Main.wav", 3.0),
    ("vibes_C5_hard.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Vibraphone/Hard Mallets/Vibes_hard_C5_v3_rr1_Main.wav", 3.0),
    ("vibes_E5_soft.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Vibraphone/Soft Mallets/Vibes_soft_E5_v1_rr1_Main.wav", 3.0),
    ("vibes_E5_hard.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Vibraphone/Hard Mallets/Vibes_hard_E5_v3_rr1_Main.wav", 3.0),

    # =========================================================================
    # 6. TUBULAR BELLS / CHIMES (C3..A#3 from TB1 + C4..F5 from TB2)
    # =========================================================================
    ("chimes_C3_pp.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 1/chimes_C3_pp_rr2.wav", 5.0),
    ("chimes_C3_ff.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 1/chimes_C3_f_rr1.wav", 5.0),
    ("chimes_D3_pp.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 1/chimes_D3_pp_rr3.wav", 5.0),
    ("chimes_D3_ff.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 1/chimes_D3_ff_rr1.wav", 5.0),
    ("chimes_E3_pp.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 1/chimes_E3_pp_rr1.wav", 5.0),
    ("chimes_E3_ff.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 1/chimes_E3_ff_rr2.wav", 5.0),
    ("chimes_Fs3_pp.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 1/chimes_F#3_p_rr1.wav", 5.0),
    ("chimes_Fs3_ff.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 1/chimes_F#3_fff_rr1.wav", 5.0),
    ("chimes_Gs3_pp.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 1/chimes_G#3_p_rr2.wav", 5.0),
    ("chimes_Gs3_ff.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 1/chimes_G#3_ff_rr1.wav", 5.0),
    ("chimes_As3_pp.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 1/chimes_A#3_pp_rr1.wav", 5.0),
    ("chimes_As3_ff.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 1/chimes_A#3_ff_rr1.wav", 5.0),

    ("tb_C4_v1.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 2/TB_hit_C4_v2_1.wav", 4.8),
    ("tb_C4_v2.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 2/TB_hit_C4_v4_1.wav", 4.8),
    ("tb_D4_v1.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 2/TB_hit_D4_v2_1.wav", 4.8),
    ("tb_D4_v2.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 2/TB_hit_D4_v4_2.wav", 4.8),
    ("tb_E4_v1.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 2/TB_hit_E4_v2_1.wav", 4.8),
    ("tb_E4_v2.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 2/TB_hit_E4_v4_1.wav", 4.8),
    ("tb_F4_v1.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 2/TB_hit_F4_v2_2.wav", 4.8),
    ("tb_F4_v2.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 2/TB_hit_F4_v4_1.wav", 4.8),
    ("tb_G4_v1.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 2/TB_hit_G4_v2_1.wav", 4.8),
    ("tb_G4_v2.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 2/TB_hit_G4_v4_1.wav", 4.8),
    ("tb_A4_v1.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 2/TB_hit_A4_v2_1.wav", 4.8),
    ("tb_A4_v2.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 2/TB_hit_A4_v4_1.wav", 4.8),
    ("tb_B4_v1.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 2/TB_hit_B4_v2_1.wav", 4.8),
    ("tb_B4_v2.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 2/TB_hit_B4_v4_1.wav", 4.8),
    ("tb_C5_v1.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 2/TB_hit_C5_v2_1.wav", 4.5),
    ("tb_C5_v2.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 2/TB_hit_C5_v4_1.wav", 4.5),
    ("tb_D5_v1.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 2/TB_hit_D5_v2_2.wav", 4.5),
    ("tb_D5_v2.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 2/TB_hit_D5_v4_1.wav", 4.5),
    ("tb_E5_v1.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 2/TB_hit_E5_v2_1.wav", 4.5),
    ("tb_E5_v2.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 2/TB_hit_E5_v4_2.wav", 4.5),
    ("tb_F5_v1.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 2/TB_hit_F5_v2_2.wav", 4.5),
    ("tb_F5_v2.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Tubular Bells 2/TB_hit_F5_v4_1.wav", 4.5),

    # =========================================================================
    # 7. GRAN CASSA / CONCERT BASS DRUM (Bass Drum 2)
    # =========================================================================
    ("grancassa_pp1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Bass Drum 2/bassdrum_hit_pp1.wav", 3.5),
    ("grancassa_mp1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Bass Drum 2/bassdrum_hit_mp1.wav", 3.8),
    ("grancassa_mf1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Bass Drum 2/bassdrum_hit_mf1.wav", 4.0),
    ("grancassa_f.flac",   VCSL_BASE + "Membranophones/Struck Membranophones/Bass Drum 2/bassdrum_hit_f.wav", 4.2),
    ("grancassa_ff.flac",  VCSL_BASE + "Membranophones/Struck Membranophones/Bass Drum 2/bassdrum_hit_ff.wav", 4.5),
    ("grancassa_roll_mf.flac",  VCSL_BASE + "Membranophones/Struck Membranophones/Bass Drum 2/bassdrum_roll_mf.wav", 4.5),
    ("grancassa_roll_ff.flac",  VCSL_BASE + "Membranophones/Struck Membranophones/Bass Drum 2/bassdrum_roll_ff.wav", 4.5),
    ("grancassa_cresc.flac",    VCSL_BASE + "Membranophones/Struck Membranophones/Bass Drum 2/bassdrum_cresc_med.wav", 4.5),

    # =========================================================================
    # 8. CONCERT SNARE DRUM (Snare Drum, Modern 1)
    # =========================================================================
    ("snare_on_v1_rr1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Snare Drum, Modern 1/Snare2_HitSN_v3_rr1_Mid.wav", 1.8),
    ("snare_on_v1_rr2.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Snare Drum, Modern 1/Snare2_HitSN_v3_rr2_Mid.wav", 1.8),
    ("snare_on_v2_rr1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Snare Drum, Modern 1/Snare2_HitSN_v6_rr1_Mid.wav", 1.8),
    ("snare_on_v2_rr2.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Snare Drum, Modern 1/Snare2_HitSN_v6_rr2_Mid.wav", 1.8),
    ("snare_on_v3_rr1.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Snare Drum, Modern 1/Snare2_HitSN_v9_rr1_Mid.wav", 2.0),
    ("snare_on_v3_rr2.flac", VCSL_BASE + "Membranophones/Struck Membranophones/Snare Drum, Modern 1/Snare2_HitSN_v9_rr2_Mid.wav", 2.0),
    ("snare_off_v1.flac",    VCSL_BASE + "Membranophones/Struck Membranophones/Snare Drum, Modern 1/Snare2_HitNS_v2_rr1_Mid.wav", 1.8),
    ("snare_off_v2.flac",    VCSL_BASE + "Membranophones/Struck Membranophones/Snare Drum, Modern 1/Snare2_HitNS_v5_rr1_Mid.wav", 1.8),
    ("snare_off_v3.flac",    VCSL_BASE + "Membranophones/Struck Membranophones/Snare Drum, Modern 1/Snare2_HitNS_v6_rr1_Mid.wav", 1.8),
    ("snare_roll_v1.flac",   VCSL_BASE + "Membranophones/Struck Membranophones/Snare Drum, Modern 1/Snare2_rollSN_v2_rr1_Mid.wav", 4.0),
    ("snare_roll_v2.flac",   VCSL_BASE + "Membranophones/Struck Membranophones/Snare Drum, Modern 1/Snare2_rollSN_v4_rr1_Mid.wav", 4.0),
    ("snare_roll_v3.flac",   VCSL_BASE + "Membranophones/Struck Membranophones/Snare Drum, Modern 1/Snare2_rollSN_v5_rr2_Mid.wav", 4.0),
    ("snare_tap_rr1.flac",   VCSL_BASE + "Membranophones/Struck Membranophones/Snare Drum, Modern 1/Snare2_taps_v4_rr1_Mid.wav", 1.2),
    ("snare_tap_rr2.flac",   VCSL_BASE + "Membranophones/Struck Membranophones/Snare Drum, Modern 1/Snare2_taps_v4_rr2_Mid.wav", 1.2),

    # =========================================================================
    # 9. TRIANGLES (Open, Muted, Roll — Triangles 1, 3, 6)
    # =========================================================================
    ("tri_open_v1_rr1.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Triangles/Triangle3_Hit_v1_rr1_Mid.wav", 3.8),
    ("tri_open_v1_rr2.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Triangles/Triangle3_Hit_v1_rr2_Mid.wav", 3.8),
    ("tri_open_v2_rr1.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Triangles/Triangle3_Hit_v2_rr1_Mid.wav", 4.0),
    ("tri_open_v2_rr2.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Triangles/Triangle3_Hit_v2_rr2_Mid.wav", 4.0),
    ("tri6_open_v1.flac",    VCSL_BASE + "Idiophones/Struck Idiophones/Triangles/Triangle6_Hit_v1_rr1_Mid.wav", 4.0),
    ("tri6_open_v2.flac",    VCSL_BASE + "Idiophones/Struck Idiophones/Triangles/Triangle6_Hit_v2_rr1_Mid.wav", 4.0),

    ("tri_mute_v1_rr1.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Triangles/Triangle3_HitM_v1_rr1_Mid.wav", 1.5),
    ("tri_mute_v1_rr2.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Triangles/Triangle3_HitM_v1_rr2_Mid.wav", 1.5),
    ("tri_mute_v2_rr1.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Triangles/Triangle3_HitFM_v2_rr1_Mid.wav", 1.5),
    ("tri_mute_v2_rr2.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Triangles/Triangle3_HitFM_v2_rr2_Mid.wav", 1.5),

    ("tri_roll_1.flac",      VCSL_BASE + "Idiophones/Struck Idiophones/Triangles/Triangle3_Roll_v2_rr1_Mid.wav", 4.0),
    ("tri_roll_2.flac",      VCSL_BASE + "Idiophones/Struck Idiophones/Triangles/Triangle1_Roll_rr1_Mid.wav", 4.0),
    ("tri_roll_3.flac",      VCSL_BASE + "Idiophones/Struck Idiophones/Triangles/Triangle6_Roll_v2_rr1_Mid.wav", 4.0),

    # =========================================================================
    # 10. CLASH CYMBALS / PIATTI (Clash Cymbals 1)
    # =========================================================================
    ("piatti_pp.flac",       VCSL_BASE + "Idiophones/Struck Idiophones/Clash Cymbals 1/cymbal_crash1_pp1.wav", 4.5),
    ("piatti_mp.flac",       VCSL_BASE + "Idiophones/Struck Idiophones/Clash Cymbals 1/cymbal_crash1_mp1.wav", 4.8),
    ("piatti_mf.flac",       VCSL_BASE + "Idiophones/Struck Idiophones/Clash Cymbals 1/cymbal_crash1_mf1.wav", 5.0),
    ("piatti_ff_rr1.flac",   VCSL_BASE + "Idiophones/Struck Idiophones/Clash Cymbals 1/cymbal_crash1_ff2.wav", 5.5),
    ("piatti_ff_rr2.flac",   VCSL_BASE + "Idiophones/Struck Idiophones/Clash Cymbals 1/cymbal_crash1_ff3.wav", 5.5),
    ("piatti_short_rr1.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Clash Cymbals 1/cymbal_crash1_short1.wav", 2.0),
    ("piatti_short_rr2.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Clash Cymbals 1/cymbal_crash1_short2.wav", 2.0),

    # =========================================================================
    # 11. SUSPENDED CYMBAL (Suspended Cymbal 1)
    # =========================================================================
    ("suscymb_pp.flac",      VCSL_BASE + "Idiophones/Struck Idiophones/Suspended Cymbal 1/susCymb1_hit_pp1.wav", 4.5),
    ("suscymb_mp.flac",      VCSL_BASE + "Idiophones/Struck Idiophones/Suspended Cymbal 1/susCymb1_hit_mp1.wav", 4.8),
    ("suscymb_f.flac",       VCSL_BASE + "Idiophones/Struck Idiophones/Suspended Cymbal 1/susCymb1_hit_f1.wav", 5.0),
    ("suscymb_fff.flac",     VCSL_BASE + "Idiophones/Struck Idiophones/Suspended Cymbal 1/susCymb1_hit_fff1.wav", 5.5),
    ("suscymb_bell.flac",    VCSL_BASE + "Idiophones/Struck Idiophones/Suspended Cymbal 1/susCymb1_hit_bell_mf1.wav", 4.0),
    ("suscymb_cresc2s.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Suspended Cymbal 1/susCymb1_cresc_2s.wav", 4.5),
    ("suscymb_cresc4s.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Suspended Cymbal 1/susCymb1_cresc_4s.wav", 5.5),

    # =========================================================================
    # 12. TAM-TAM / SYMPHONIC GONG (Gong 1)
    # =========================================================================
    ("gong_p.flac",          VCSL_BASE + "Idiophones/Struck Idiophones/Gong 1/gong_p.wav", 5.5),
    ("gong_mf.flac",         VCSL_BASE + "Idiophones/Struck Idiophones/Gong 1/gong_mf.wav", 6.0),
    ("gong_f.flac",          VCSL_BASE + "Idiophones/Struck Idiophones/Gong 1/gong_f.wav", 6.0),
    ("gong_fff.flac",        VCSL_BASE + "Idiophones/Struck Idiophones/Gong 1/gong_fff.wav", 6.5),
    ("gong_scrape.flac",     VCSL_BASE + "Idiophones/Struck Idiophones/Gong 1/gong_scrape_mf.wav", 4.5),

    # =========================================================================
    # 13. TAMBOURINE (Tambourine 1)
    # =========================================================================
    ("tamb_hit_v1.flac",     VCSL_BASE + "Idiophones/Struck Idiophones/Tambourine 1/Tamb1_Hit_v1_rr1_Mid.wav", 1.5),
    ("tamb_hit_v2.flac",     VCSL_BASE + "Idiophones/Struck Idiophones/Tambourine 1/Tamb1_Hit_v2_rr1_Mid.wav", 1.5),
    ("tamb_shake_rr1.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Tambourine 1/Tamb1_Shake_rr1_Mid.wav", 1.5),
    ("tamb_shake_rr2.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Tambourine 1/Tamb1_Shake_rr2_Mid.wav", 1.5),
    ("tamb_roll_v1.flac",    VCSL_BASE + "Idiophones/Struck Idiophones/Tambourine 1/Tamb1_Roll_v1_rr1_Mid.wav", 3.2),
    ("tamb_roll_v2.flac",    VCSL_BASE + "Idiophones/Struck Idiophones/Tambourine 1/Tamb1_Roll_v3_rr1_Mid.wav", 3.2),

    # =========================================================================
    # 14. AUXILIARY SYMPHONIC PERCUSSION (Slapstick, Sleigh Bells, Woodblock, Bell Tree, Anvil, Finger Cymbals)
    # =========================================================================
    ("slapstick_v1.flac",    VCSL_BASE + "Idiophones/Struck Idiophones/Slapstick/slapstick_quiet_rr1.wav", 1.2),
    ("slapstick_v2_rr1.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Slapstick/slapstick_rr1.wav", 1.2),
    ("slapstick_v2_rr2.flac", VCSL_BASE + "Idiophones/Struck Idiophones/Slapstick/slapstick_rr2.wav", 1.2),

    ("sleigh_hit_rr1.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Sleigh Bells/Sleighbells_Hit_rr1_Mid.wav", 1.8),
    ("sleigh_hit_rr2.flac",  VCSL_BASE + "Idiophones/Struck Idiophones/Sleigh Bells/Sleighbells_Hit_rr2_Mid.wav", 1.8),
    ("sleigh_shake.flac",    VCSL_BASE + "Idiophones/Struck Idiophones/Sleigh Bells/sleighbell1_shake1.wav", 2.5),

    ("wood_pp.flac",         VCSL_BASE + "Idiophones/Struck Idiophones/Woodblock/wood_click_pp_rr1.wav", 1.0),
    ("wood_mp.flac",         VCSL_BASE + "Idiophones/Struck Idiophones/Woodblock/wood_click_mp.wav", 1.0),
    ("wood_f.flac",          VCSL_BASE + "Idiophones/Struck Idiophones/Woodblock/wood_click_f_rr1.wav", 1.0),
    ("wood_ff.flac",         VCSL_BASE + "Idiophones/Struck Idiophones/Woodblock/wood_click_ff.wav", 1.0),

    ("belltree_1.flac",      VCSL_BASE + "Idiophones/Struck Idiophones/Bell Tree/Stroke/BellTree_Stroke_1_Mid.wav", 3.5),
    ("belltree_2.flac",      VCSL_BASE + "Idiophones/Struck Idiophones/Bell Tree/Stroke/BellTree_Stroke_4_Mid.wav", 3.5),
    ("belltree_3.flac",      VCSL_BASE + "Idiophones/Struck Idiophones/Bell Tree/Stroke/BellTree_Stroke_10_Mid.wav", 3.5),

    ("anvil_v1.flac",        VCSL_BASE + "Idiophones/Struck Idiophones/Anvil/Anvil_Hit1_v1_rr1_Mid.wav", 2.5),
    ("anvil_v2.flac",        VCSL_BASE + "Idiophones/Struck Idiophones/Anvil/Anvil_Hit1_v2_rr1_Mid.wav", 2.5),
    ("anvil_v3.flac",        VCSL_BASE + "Idiophones/Struck Idiophones/Anvil/Anvil_Hit1_v3_rr1_Mid.wav", 2.5),

    ("fing_cymb.flac",       VCSL_BASE + "Idiophones/Struck Idiophones/Finger Cymbals/Fing_Cymb.wav", 3.5),
]


def download_and_encode(filename: str, url: str, max_dur: float) -> tuple[str, int]:
    dest = os.path.join(OUT_DIR, filename)
    if os.path.exists(dest) and os.path.getsize(dest) > 256:
        return filename, os.path.getsize(dest)

    prefix = "https://raw.githubusercontent.com/"
    assert url.startswith(prefix)
    rest = url[len(prefix):]
    safe_url = prefix + urllib.parse.quote(rest, safe="/")

    req = urllib.request.Request(safe_url, headers={"User-Agent": "DonKeySymphonicPerc/1.0"})
    with urllib.request.urlopen(req, timeout=45) as resp:
        data = resp.read()
    if data[:4] != b"RIFF" or data[8:12] != b"WAVE":
        raise ValueError(f"Invalid WAV header in {filename}")

    with tempfile.NamedTemporaryFile(suffix=".wav", delete=False) as tmp:
        tmp.write(data)
        tmp_path = tmp.name

    try:
        # Trim trailing silence below -65dB, clamp max_dur with smooth 80ms fade-out, convert to 44.1kHz 16-bit lossless FLAC
        fade_start = max(0.2, max_dur - 0.10)
        af = (
            f"silenceremove=start_periods=1:start_duration=0:start_threshold=-70dB,"
            f"areverse,silenceremove=start_periods=1:start_duration=0.05:start_threshold=-64dB,areverse,"
            f"atrim=0:{max_dur:.2f},"
            f"afade=t=out:st={fade_start:.2f}:d=0.10"
        )
        cmd = [
            "ffmpeg", "-y", "-v", "error",
            "-i", tmp_path,
            "-af", af,
            "-ar", "44100",
            "-sample_fmt", "s16",
            "-c:a", "flac",
            "-compression_level", "8",
            dest,
        ]
        subprocess.run(cmd, check=True)
    finally:
        if os.path.exists(tmp_path):
            os.remove(tmp_path)

    return filename, os.path.getsize(dest)


def main() -> int:
    os.makedirs(OUT_DIR, exist_ok=True)
    total_bytes = 0
    errors = []
    with ThreadPoolExecutor(max_workers=8) as pool:
        futs = {pool.submit(download_and_encode, fn, url, dur): fn for fn, url, dur in SAMPLES}
        for fut in as_completed(futs):
            fn = futs[fut]
            try:
                name, size = fut.result()
                total_bytes += size
            except Exception as exc:
                errors.append((fn, str(exc)))

    if errors:
        for fn, err in errors:
            print(f"ERROR {fn}: {err}", file=sys.stderr)
        return 1

    print(f"Prepared {len(SAMPLES)} CC0 lossless FLAC samples ({total_bytes / (1024 * 1024):.2f} MB) in {OUT_DIR}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
