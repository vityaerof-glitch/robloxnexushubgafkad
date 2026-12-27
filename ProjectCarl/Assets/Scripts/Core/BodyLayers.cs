namespace ProjectCarl.Core
{
    /// <summary>Tissue depth order. A projectile walks this list from the outside in.</summary>
    public enum BodyLayer
    {
        Skin = 0,
        Dermis = 1,
        SubcutaneousFat = 2,
        Muscle = 3,
        Bone = 4,
        Organ = 5
    }

    /// <summary>
    /// Physical constants of the tissue stack. Values are tuned so a 9mm round stops in
    /// the muscle of a limb, an AK reaches the bone, and a .308 punches through a femur.
    /// </summary>
    public static class BodyLayers
    {
        public static readonly string[] Names =
        {
            "Skin",
            "Dermis",
            "Subcutaneous Fat",
            "Muscle",
            "Bone",
            "Organ"
        };

        /// <summary>Millimetres of penetration budget a projectile has to spend to cross the layer.</summary>
        public static float PenetrationCostMm(BodyLayer layer, LimbType limb)
        {
            switch (layer)
            {
                case BodyLayer.Skin: return 2.0f;
                case BodyLayer.Dermis: return 1.2f;
                case BodyLayer.SubcutaneousFat: return 7.0f;
                case BodyLayer.Muscle: return 9.0f;
                case BodyLayer.Bone:
                    switch (limb)
                    {
                        case LimbType.Head: return 14.0f;      // skull
                        case LimbType.Torso: return 7.0f;      // ribs
                        case LimbType.Stomach: return 6.0f;    // costal cartilage + soft belly
                        case LimbType.Pelvis: return 9.0f;
                        case LimbType.Neck: return 10.0f;
                        default:
                            if (limb == LimbType.LeftUpperLeg || limb == LimbType.RightUpperLeg ||
                                limb == LimbType.LeftLowerLeg || limb == LimbType.RightLowerLeg)
                                return 12.0f;                  // femur / tibia
                            return 8.0f;                       // humerus / radius
                    }
                case BodyLayer.Organ: return 0f;
            }
            return 0f;
        }

        /// <summary>Fraction of the projectile energy absorbed by the layer.</summary>
        public static float EnergyAbsorption(BodyLayer layer)
        {
            switch (layer)
            {
                case BodyLayer.Skin: return 0.08f;
                case BodyLayer.Dermis: return 0.05f;
                case BodyLayer.SubcutaneousFat: return 0.07f;
                case BodyLayer.Muscle: return 0.20f;
                case BodyLayer.Bone: return 0.30f;
                case BodyLayer.Organ: return 0.30f;
            }
            return 0f;
        }

        /// <summary>External bleeding (ml/min) added when the layer is opened up.</summary>
        public static float BleedContribution(BodyLayer layer)
        {
            switch (layer)
            {
                case BodyLayer.Skin: return 0f;
                case BodyLayer.Dermis: return 5f;
                case BodyLayer.SubcutaneousFat: return 8f;
                case BodyLayer.Muscle: return 25f;
                case BodyLayer.Bone: return 12f;
                case BodyLayer.Organ: return 0f;
            }
            return 0f;
        }

        /// <summary>Total thickness of a limb, used to decide when a blade dismembers it.</summary>
        public static float LimbThicknessMm(LimbType limb)
        {
            float sum = 0f;
            for (int i = 0; i <= (int)BodyLayer.Bone; i++)
            {
                sum += PenetrationCostMm((BodyLayer)i, limb);
            }
            return sum;
        }

        public static string Describe(BodyLayer layer)
        {
            int index = (int)layer;
            if (index < 0 || index >= Names.Length) return "Tissue";
            return Names[index];
        }
    }
}
