using System.Collections.Generic;

namespace ProjectCarl.Core
{
    /// <summary>Every collidable region of the test subject.</summary>
    public enum LimbType
    {
        Head = 0,
        Neck,
        Torso,
        Stomach,
        Pelvis,
        LeftUpperArm,
        LeftLowerArm,
        LeftHand,
        RightUpperArm,
        RightLowerArm,
        RightHand,
        LeftUpperLeg,
        LeftLowerLeg,
        LeftFoot,
        RightUpperLeg,
        RightLowerLeg,
        RightFoot
    }

    /// <summary>Organs and bones that can be damaged independently.</summary>
    public enum OrganType
    {
        None = 0,
        Brain,
        Heart,
        Lungs,
        Liver,
        Stomach,
        Spleen,
        Aorta,
        SpineCervical,
        SpineThoracic,
        SpineLumbar,
        KidneyLeft,
        KidneyRight,
        FemurLeft,
        FemurRight,
        HumerusLeft,
        HumerusRight,
        TibiaLeft,
        TibiaRight,
        RadiusLeft,
        RadiusRight
    }

    /// <summary>Broad body region, used for AI, HUD grouping and gameplay rules.</summary>
    public enum BodyRegion
    {
        Head = 0,
        Torso,
        UpperExtremity,
        LowerExtremity
    }

    public static class Anatomy
    {
        public static readonly string[] LimbNames =
        {
            "Head", "Neck", "Chest", "Abdomen", "Pelvis",
            "Left Upper Arm", "Left Forearm", "Left Hand",
            "Right Upper Arm", "Right Forearm", "Right Hand",
            "Left Thigh", "Left Shin", "Left Foot",
            "Right Thigh", "Right Shin", "Right Foot"
        };

        public static readonly string[] OrganNames =
        {
            "None", "Brain", "Heart", "Lungs", "Liver", "Stomach", "Spleen", "Aorta",
            "Cervical Spine", "Thoracic Spine", "Lumbar Spine", "Left Kidney", "Right Kidney",
            "Left Femur", "Right Femur", "Left Humerus", "Right Humerus",
            "Left Tibia", "Right Tibia", "Left Radius", "Right Radius"
        };

        public static string LimbName(LimbType limb)
        {
            int index = (int)limb;
            if (index < 0 || index >= LimbNames.Length) return "Unknown";
            return LimbNames[index];
        }

        public static string OrganName(OrganType organ)
        {
            int index = (int)organ;
            if (index < 0 || index >= OrganNames.Length) return "None";
            return OrganNames[index];
        }

        public static BodyRegion RegionOf(LimbType limb)
        {
            switch (limb)
            {
                case LimbType.Head:
                case LimbType.Neck:
                    return BodyRegion.Head;
                case LimbType.Torso:
                case LimbType.Stomach:
                case LimbType.Pelvis:
                    return BodyRegion.Torso;
                case LimbType.LeftUpperLeg:
                case LimbType.RightUpperLeg:
                case LimbType.LeftLowerLeg:
                case LimbType.RightLowerLeg:
                case LimbType.LeftFoot:
                case LimbType.RightFoot:
                    return BodyRegion.LowerExtremity;
                default:
                    return BodyRegion.UpperExtremity;
            }
        }

        public static bool IsArm(LimbType limb)
        {
            return RegionOf(limb) == BodyRegion.UpperExtremity;
        }

        public static bool IsLeg(LimbType limb)
        {
            return RegionOf(limb) == BodyRegion.LowerExtremity;
        }

        /// <summary>Organs that live inside a given limb. Bones are included, they fracture.</summary>
        public static OrganType[] OrgansIn(LimbType limb)
        {
            switch (limb)
            {
                case LimbType.Head:
                    return new[] { OrganType.Brain, OrganType.SpineCervical };
                case LimbType.Neck:
                    return new[] { OrganType.SpineCervical, OrganType.Aorta };
                case LimbType.Torso:
                    return new[] { OrganType.Heart, OrganType.Lungs, OrganType.SpineThoracic, OrganType.Aorta };
                case LimbType.Stomach:
                    return new[] { OrganType.Liver, OrganType.Stomach, OrganType.Spleen };
                case LimbType.Pelvis:
                    return new[] { OrganType.SpineLumbar, OrganType.KidneyLeft, OrganType.KidneyRight, OrganType.Aorta };
                case LimbType.LeftUpperArm: return new[] { OrganType.HumerusLeft };
                case LimbType.RightUpperArm: return new[] { OrganType.HumerusRight };
                case LimbType.LeftLowerArm: return new[] { OrganType.RadiusLeft };
                case LimbType.RightLowerArm: return new[] { OrganType.RadiusRight };
                case LimbType.LeftUpperLeg: return new[] { OrganType.FemurLeft };
                case LimbType.RightUpperLeg: return new[] { OrganType.FemurRight };
                case LimbType.LeftLowerLeg: return new[] { OrganType.TibiaLeft };
                case LimbType.RightLowerLeg: return new[] { OrganType.TibiaRight };
                default:
                    return new OrganType[0];
            }
        }

        /// <summary>Organs that are immediately lethal when destroyed.</summary>
        public static bool IsVitalOrgan(OrganType organ)
        {
            return organ == OrganType.Brain || organ == OrganType.Heart;
        }

        /// <summary>Organ that carries the "special" status message when it is destroyed.</summary>
        public static string OrganDeathMessage(OrganType organ)
        {
            switch (organ)
            {
                case OrganType.Brain: return "BRAIN DESTROYED";
                case OrganType.Heart: return "CARDIAC ARREST";
                case OrganType.Aorta: return "AORTIC RUPTURE";
                case OrganType.Lungs: return "BILATERAL PNEUMOTHORAX";
                case OrganType.SpineCervical: return "SPINAL CORD CUT AT C3";
                case OrganType.SpineThoracic: return "SPINAL CORD CUT AT T5";
                case OrganType.SpineLumbar: return "SPINAL CORD CUT AT L1";
                default: return OrganName(organ).ToUpperInvariant() + " DESTROYED";
            }
        }

        /// <summary>All limbs in a stable order, used by the HUD and the test harness.</summary>
        public static readonly LimbType[] AllLimbs =
        {
            LimbType.Head, LimbType.Neck, LimbType.Torso, LimbType.Stomach, LimbType.Pelvis,
            LimbType.LeftUpperArm, LimbType.LeftLowerArm, LimbType.LeftHand,
            LimbType.RightUpperArm, LimbType.RightLowerArm, LimbType.RightHand,
            LimbType.LeftUpperLeg, LimbType.LeftLowerLeg, LimbType.LeftFoot,
            LimbType.RightUpperLeg, LimbType.RightLowerLeg, LimbType.RightFoot
        };
    }
}
