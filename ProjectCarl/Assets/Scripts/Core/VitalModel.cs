namespace ProjectCarl.Core
{
    /// <summary>Neurological status of the subject, used for the medical monitor.</summary>
    public enum NeuroState
    {
        Intact = 0,
        Concussed,
        SevereConcussion,
        SpinalCordSevered,
        BrainstemDestroyed,
        BrainDestroyed
    }

    /// <summary>
    /// Vitals: heart rate, blood pressure, respiration, consciousness and the
    /// neurological read-out. Everything is derived from the damage + blood model.
    /// </summary>
    public sealed class VitalModel
    {
        public float HeartRate = 72f;
        public float Systolic = 118f;
        public float Diastolic = 76f;
        public float Respiration = 14f;
        public float Consciousness = 1f;
        public bool HeartStopped;
        public bool BreathingStopped;
        public NeuroState Neuro = NeuroState.Intact;
        public bool Dead;
        public string DeadCause = "";

        public bool Alive
        {
            get { return !Dead; }
        }

        public string NeuroLabel
        {
            get
            {
                switch (Neuro)
                {
                    case NeuroState.Intact: return "INTACT";
                    case NeuroState.Concussed: return "MILD CONCUSSION";
                    case NeuroState.SevereConcussion: return "SEVERE CONCUSSION";
                    case NeuroState.SpinalCordSevered: return "SPINAL CORD CUT";
                    case NeuroState.BrainstemDestroyed: return "BRAINSTEM DESTROYED";
                    case NeuroState.BrainDestroyed: return "BRAIN DESTROYED";
                }
                return "UNKNOWN";
            }
        }

        public void Tick(float dt, DamageModel damage, BloodModel blood)
        {
            if (Dead) return;

            // Heart: stopped when the myocardium is gone or the blood ran out.
            bool heartDestroyed = damage.Organ(OrganType.Heart).Destroyed;
            bool brainDestroyed = damage.Organ(OrganType.Brain).Destroyed;
            bool brainstemDestroyed = damage.Organ(OrganType.SpineCervical).Health <= 0.35f;

            if (heartDestroyed || blood.Dead)
            {
                HeartStopped = true;
                HeartRate = MathUtil.MoveTowards(HeartRate, 0f, dt * 18f);
                if (blood.Dead)
                {
                    Dead = true;
                    DeadCause = blood.DeadCause;
                }
                if (heartDestroyed)
                {
                    Dead = true;
                    DeadCause = "cardiac arrest";
                }
            }
            else
            {
                float stress = blood.ShockLevel * 70f;
                float exertion = damage.ExternalBleedPerMin * 0.012f;
                float target = 72f + stress + exertion;
                if (brainDestroyed || brainstemDestroyed) target = 0f;
                HeartRate = MathUtil.MoveTowards(HeartRate, target, dt * 12f);
            }

            // Blood pressure collapses with the blood volume.
            float pressureScale = MathUtil.Lerp(0.35f, 1f, blood.Fraction);
            float targetSystolic = 118f * pressureScale + blood.ShockLevel * 15f;
            float targetDiastolic = 76f * pressureScale;
            Systolic = MathUtil.MoveTowards(Systolic, targetSystolic, dt * 22f);
            Diastolic = MathUtil.MoveTowards(Diastolic, targetDiastolic, dt * 22f);

            // Respiration depends on the lungs and on the brainstem.
            bool lungsDestroyed = damage.Organ(OrganType.Lungs).Health <= 0f;
            if (lungsDestroyed || brainstemDestroyed)
            {
                BreathingStopped = true;
                Respiration = MathUtil.MoveTowards(Respiration, 0f, dt * 14f);
            }
            else
            {
                BreathingStopped = false;
                float respTarget = 14f + blood.ShockLevel * 16f;
                if (damage.Organ(OrganType.Lungs).Health < 0.6f) respTarget += 8f;
                Respiration = MathUtil.MoveTowards(Respiration, respTarget, dt * 6f);
            }

            // Consciousness: head trauma, shock and loss of brainstem activity.
            float brainHealth = damage.Organ(OrganType.Brain).Health;
            float headTrauma = 1f - brainHealth;
            float targetConsciousness = MathUtil.Clamp01(1f - headTrauma * 1.3f - blood.ShockLevel * 0.6f);
            if (brainstemDestroyed) targetConsciousness = 0f;
            if (brainDestroyed) targetConsciousness = 0f;
            Consciousness = MathUtil.MoveTowards(Consciousness, targetConsciousness, dt * 0.6f);

            // Neurological read-out.
            if (brainDestroyed)
            {
                Neuro = NeuroState.BrainDestroyed;
                Dead = true;
                DeadCause = DeadCause ?? "brain destroyed";
            }
            else if (brainstemDestroyed)
            {
                Neuro = NeuroState.BrainstemDestroyed;
            }
            else if (damage.Organ(OrganType.SpineCervical).Health <= 0f ||
                     damage.Organ(OrganType.SpineThoracic).Health <= 0f ||
                     damage.Organ(OrganType.SpineLumbar).Health <= 0f)
            {
                Neuro = NeuroState.SpinalCordSevered;
            }
            else if (headTrauma > 0.55f)
            {
                Neuro = NeuroState.SevereConcussion;
            }
            else if (headTrauma > 0.12f)
            {
                Neuro = NeuroState.Concussed;
            }
            else
            {
                Neuro = NeuroState.Intact;
            }

            // Irreversible shock death.
            if (blood.Shock && blood.VolumeMl <= 900f)
            {
                Dead = true;
                DeadCause = DeadCause ?? "hypovolaemic shock";
            }
        }
    }
}
