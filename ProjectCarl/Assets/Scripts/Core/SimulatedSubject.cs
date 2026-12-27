namespace ProjectCarl.Core
{
    /// <summary>Physical state of the mannequin, driven by the simulation.</summary>
    public enum SubjectState
    {
        Standing = 0,
        Collapsed,
        Deceased
    }

    /// <summary>
    /// A complete test subject: anatomy, damage, blood and vitals.
    /// The Unity layer owns the visuals, this class owns the truth.
    /// </summary>
    public sealed class SimulatedSubject
    {
        /// <summary>
        /// The laboratory clock runs faster than real time so that blood loss and
        /// vital sign changes stay visible during a short play session.
        /// </summary>
        public const float TimeScale = 3f;

        public string Id = "CARL-01";
        public readonly DamageModel Damage = new DamageModel();
        public readonly BloodModel Blood = new BloodModel();
        public readonly VitalModel Vitals = new VitalModel();
        public SubjectState State = SubjectState.Standing;
        public float AliveTime;

        public bool Dead
        {
            get { return Vitals.Dead || Blood.Dead || Damage.IsDead; }
        }

        public void Tick(float dt)
        {
            AliveTime += dt;
            Damage.Tick(dt);
            Blood.Tick(dt, Damage.ExternalBleedPerMin, Damage.InternalBleedPerMin);
            Vitals.Tick(dt, Damage, Blood);

            if (Dead)
            {
                State = SubjectState.Deceased;
                if (string.IsNullOrEmpty(Vitals.DeadCause))
                {
                    Vitals.DeadCause = Damage.FatalCause ?? "vital failure";
                }
            }
            else if (State == SubjectState.Standing && Vitals.Consciousness <= 0.15f)
            {
                State = SubjectState.Collapsed;
            }
        }

        /// <summary>Short human readable status used by the HUD and by the test harness.</summary>
        public string StatusLine
        {
            get
            {
                if (Dead) return "DECEASED - " + (Vitals.DeadCause ?? "vital failure").ToUpperInvariant();
                if (Vitals.HeartStopped) return "CARDIAC ARREST";
                if (Vitals.Neuro == NeuroState.SpinalCordSevered) return "PARALYSED";
                if (Blood.Shock) return "SHOCK";
                if (Vitals.Consciousness < 0.4f) return "UNCONSCIOUS";
                return "ALIVE";
            }
        }
    }
}
