#!/usr/bin/env python3
"""Design sanity check for the PROJECT CARL injury model.

This script mirrors the numeric rules implemented in
Assets/Scripts/Core/*.cs (the C# stays the single source of truth) and asserts
that the resulting gameplay behaves the way the design intends:

    * a 9mm round stops inside the muscle of a limb,
    * an AK round reaches the bone of a thigh,
    * a .308 round punches through the chest wall into the heart,
    * a .308 round to the head destroys the brain,
    * bleeding actually kills, and at a sane pace.

Run:  python3 Tools/design_check.py
"""
from __future__ import annotations

import sys

# --------------------------------------------------------------------- tissue

SKIN, DERMIS, FAT, MUSCLE, BONE, ORGAN = range(6)
LAYER_NAMES = ["Skin", "Dermis", "Subcutaneous Fat", "Muscle", "Bone", "Organ"]


def penetration_cost(layer: int, limb: str) -> float:
    if layer == SKIN:
        return 2.0
    if layer == DERMIS:
        return 1.2
    if layer == FAT:
        return 7.0
    if layer == MUSCLE:
        return 9.0
    if layer == BONE:
        if limb == "Head":
            return 14.0
        if limb == "Torso":
            return 7.0
        if limb == "Stomach":
            return 6.0
        if limb == "Pelvis":
            return 9.0
        if limb == "Neck":
            return 10.0
        if limb.endswith("UpperLeg") or limb.endswith("LowerLeg"):
            return 12.0
        return 8.0
    return 0.0


def energy_absorption(layer: int) -> float:
    return [0.08, 0.05, 0.07, 0.20, 0.30, 0.30][layer]


def bleed_contribution(layer: int) -> float:
    return [0.0, 5.0, 8.0, 25.0, 12.0, 0.0][layer]


ORGANS_IN = {
    "Head": ["Brain", "SpineCervical"],
    "Neck": ["SpineCervical", "Aorta"],
    "Torso": ["Heart", "Lungs", "SpineThoracic", "Aorta"],
    "Stomach": ["Liver", "Stomach", "Spleen"],
    "Pelvis": ["SpineLumbar", "KidneyLeft", "KidneyRight", "Aorta"],
    "LeftUpperArm": ["HumerusLeft"],
    "LeftUpperLeg": ["FemurLeft"],
}

WEAPONS = {
    #      name              penetration  energy  pellets
    "pistol9": {"pen": 22.0, "energy": 42.0, "pellets": 1},
    "shotgun12": {"pen": 11.0, "energy": 26.0, "pellets": 9},
    "ak47": {"pen": 34.0, "energy": 58.0, "pellets": 1},
    "rifle308": {"pen": 62.0, "energy": 120.0, "pellets": 1},
}


def resolve_bullet(limb: str, weapon: str, organ_bias: float = 0.0):
    """Mirror of DamageModel.ApplyBullet."""
    spec = WEAPONS[weapon]
    remaining = spec["pen"]
    pool = spec["energy"]
    deepest = SKIN
    organ = None
    fatal = False
    bleed = 0.0
    damage = 0.0

    for layer in (SKIN, DERMIS, FAT, MUSCLE, BONE):
        cost = penetration_cost(layer, limb)
        if remaining >= cost:
            remaining -= cost
            damage += pool * energy_absorption(layer)
            deepest = layer
            bleed += bleed_contribution(layer)
            if layer == BONE:
                # bone organ takes damage, fractures when it breaks
                bones = [o for o in ORGANS_IN.get(limb, []) if o.endswith(("Femur", "Tibia", "Humerus", "Radius"))]
                if bones:
                    if pool * energy_absorption(BONE) / 45.0 >= 1.0:
                        fatal = fatal or bones[0] in ("FemurLeft",)
            continue
        damage += pool * energy_absorption(layer) * 0.55
        bleed += bleed_contribution(layer) * 0.4
        deepest = layer
        return {"deepest": deepest, "organ": None, "damage": damage, "bleed": bleed, "fatal": fatal}

    candidates = ORGANS_IN.get(limb, [])
    if candidates:
        index = int(min(max(organ_bias, 0.0), 1.0) * (len(candidates) - 1) + 0.5)
        organ = candidates[index]
        organ_damage = pool * 0.55
        damage += organ_damage
        bleed += 60.0
        if organ in ("Brain", "Heart") and organ_damage / 40.0 >= 1.0:
            fatal = True
    return {"deepest": ORGAN, "organ": organ, "damage": damage, "bleed": bleed, "fatal": fatal}


# ----------------------------------------------------------------- bleeding

TOTAL_BLOOD = 5000.0
TIME_SCALE = 3.0


def survival_minutes(bleed_per_min: float) -> dict:
    """Minutes of real play until shock / exsanguination."""
    volume = TOTAL_BLOOD
    minutes = 0.0
    shock_at = None
    death_at = None
    step = 0.05
    while minutes < 120.0:
        volume -= bleed_per_min * step * TIME_SCALE
        fraction = max(0.0, volume) / TOTAL_BLOOD
        if shock_at is None and fraction < 0.55:
            shock_at = minutes
        if death_at is None and volume <= 700.0:
            death_at = minutes
            break
        minutes += step
    return {"shock_min": shock_at, "death_min": death_at, "blood_left": max(0.0, volume)}


# --------------------------------------------------------------------- tests

FAILURES = []


def check(condition: bool, message: str) -> None:
    status = "ok  " if condition else "FAIL"
    print(f"  {status} {message}")
    if not condition:
        FAILURES.append(message)


def main() -> int:
    print("PROJECT CARL - injury model design check\n")

    print("1. 9mm round into a thigh")
    r = resolve_bullet("LeftUpperLeg", "pistol9")
    check(r["deepest"] == BONE and r["organ"] is None,
          f"round stops in the femur, no organ hit (got {LAYER_NAMES[r['deepest']]}, organ={r['organ']})")
    check(r["bleed"] > 0, f"wound still bleeds ({r['bleed']:.0f} ml/min)")

    print("2. AK round into a thigh")
    r = resolve_bullet("LeftUpperLeg", "ak47")
    check(r["deepest"] == ORGAN and r["organ"] == "FemurLeft",
          f"round passes the femur and damages it (got {LAYER_NAMES[r['deepest']]}, organ={r['organ']})")

    print("3. 9mm round into the chest")
    r = resolve_bullet("Torso", "pistol9")
    check(r["organ"] is None,
          f"round does not reach the heart (got {LAYER_NAMES[r['deepest']]}, organ={r['organ']})")

    print("4. .308 round into the chest")
    r = resolve_bullet("Torso", "rifle308", organ_bias=0.0)
    check(r["deepest"] == ORGAN and r["organ"] == "Heart",
          f"round reaches the heart (got {LAYER_NAMES[r['deepest']]}, organ={r['organ']})")

    print("5. .308 round into the head")
    r = resolve_bullet("Head", "rifle308")
    check(r["fatal"], "brain is destroyed - lethal hit")

    print("6. bleeding kills at a sane pace")
    mild = survival_minutes(35.0)
    severe = survival_minutes(400.0)
    check(mild["death_min"] is None or mild["death_min"] > 30.0,
          "minor wound survives a normal session "
          f"(death after {mild['death_min']:.0f} min of play)" if mild["death_min"]
          else "minor wound is survivable")
    check(severe["death_min"] is not None and 3.0 <= severe["death_min"] <= 15.0,
          f"severed limb is fatal within minutes (death after {severe['death_min']:.1f} min of play)")

    print("7. blood model constants")
    check(TOTAL_BLOOD == 5000.0, "total circulating volume is 5000 ml")
    check(TIME_SCALE == 3.0, "laboratory clock runs at 3x real time")

    print()
    if FAILURES:
        print(f"{len(FAILURES)} check(s) failed")
        return 1
    print("all design checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
