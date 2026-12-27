# PROJECT CARL — design

## The subject

CARL is a single anatomical subject with seventeen limbs and twenty-one
organs. Every limb carries six tissue layers:

```
skin -> dermis -> fat -> muscle -> bone -> organ
```

A projectile does not simply subtract health. It spends its energy passing
through each layer, and the layer it reaches decides what the round did:

* the **penetration cost** of a layer rises with the tissue it has to cross,
* the **energy absorbed** by a layer is what it removes from the round,
* the **bleed contribution** of a layer decides how much the wound bleeds.

Because the cost is spent layer by layer, small-calibre rounds run out of
energy before they reach anything interesting, while rifle rounds punch
through into the organ cavity. The designed reference behaviour, mirrored by
the Unity prototype and asserted by the native test suite:

| shot                       | result                                            |
|----------------------------|---------------------------------------------------|
| 9 mm into the thigh        | stops in the thigh bone                           |
| AK-47 into the thigh       | damages and reaches the femur                     |
| .308 into the chest        | reaches the heart                                 |
| .308 into the head         | destroys the brain                                |
| a fresh subject            | 5000 ml of blood                                  |

## Physiology

The subject tracks blood volume, external and internal bleeding, clotting,
heart rate, systolic and diastolic pressure, respiration and consciousness.
The relationships are simple enough to reason about and strict enough to be
interesting:

* bleeding drives the blood volume down,
* losing blood lowers the blood pressure and raises the heart rate,
* the heart stops when the myocardium is destroyed or the pressure collapses,
* the brainstem controls breathing and consciousness,
* a destroyed brainstem is fatal.

The HUD monitor reports all of these live, so a shot can be read back from the
display without opening a log.

## Trauma log

Every injury writes a line into the subject's own trauma log:

```
.308BOLT RIFLE - Pelvis [Left Kidney] - organ trauma
AK-47 - Head [Cervical Spine] - organ trauma
AK-47 - Head [Brain] - organ trauma
12GA PUMP SHOT GUN - Chest - roundstopped
```

The weapon, the limb, the organ that was reached and the kind of trauma are
all recorded, which is what makes the sandbox a diagnostic tool rather than a
shooting gallery.

## The laboratory

The room is a working trauma laboratory, not an arena:

* a **hydraulic press** that descends on whatever is beneath it and crushes it,
* an **incinerator** that burns anything close enough to it,
* a **guillotine** that severs the neck,
* a **surgical winch** that applies traction to a chosen limb,
* benches, cabinets, monitors, lighting rigs and scattered props.

The player stands in the sandbox with a scalpel, a saw, a hammer, an AK-47, a
pump shotgun, a .308 rifle, a 12 gauge and the physics manipulator.

## Subject placement

CARL starts on a raised platform in the middle of the room, restrained and
alive, with the player's bench offset to one side so both the subject and the
machinery stay visible. Releasing the restraints drops the rig into a
physically simulated collapse: the limbs hit the platform, the body settles,
and the injury model keeps running on top of the simulation.

## Modes

* **Sandbox** — full equipment, no timer.
* **Survival** — hostiles spawn in waves and the player has to keep them away
  from the subject while working.
