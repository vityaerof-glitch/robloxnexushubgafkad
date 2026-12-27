namespace ProjectCarl.Core
{
    /// <summary>
    /// Blood volume bookkeeping. Circulating volume drives every other vital sign,
    /// exactly like in the reference sandbox: lose too much and the subject goes into
    /// shock, then dies - no matter how healthy the organs are.
    /// </summary>
    public sealed class BloodModel
    {
        public float VolumeMl = DamageModel.TotalBloodMl;
        public float ShockLevel;          // 0..1
        public float OxygenSaturation = 98f;
        public bool Shock;
        public bool Dead;
        public string DeadCause = "";

        public float Fraction
        {
            get { return MathUtil.Clamp01(VolumeMl / DamageModel.TotalBloodMl); }
        }

        public void Tick(float dt, float externalBleedPerMin, float internalBleedPerMin)
        {
            float lossPerMinute = externalBleedPerMin + internalBleedPerMin;
            float lossMl = lossPerMinute * (dt / 60f);
            VolumeMl = MathUtil.Max(0f, VolumeMl - lossMl);

            // Shock starts below roughly half of the circulating volume.
            float shockThreshold = 0.55f;
            if (Fraction < shockThreshold)
            {
                float depth = (shockThreshold - Fraction) / shockThreshold;
                ShockLevel = MathUtil.Clamp01(MathUtil.Max(ShockLevel, depth));
            }
            else
            {
                ShockLevel = MathUtil.MoveTowards(ShockLevel, 0f, dt * 0.02f);
            }
            Shock = ShockLevel >= 0.99f;

            // Deoxygenation follows the shock level.
            OxygenSaturation = MathUtil.Lerp(98f, 62f, ShockLevel);

            if (VolumeMl <= 700f && !Dead)
            {
                Dead = true;
                DeadCause = "exsanguination";
            }
        }
    }
}
