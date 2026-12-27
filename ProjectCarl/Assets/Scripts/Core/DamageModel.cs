using System;
using System.Collections.Generic;

namespace ProjectCarl.Core
{
    /// <summary>State of a single limb of the test subject.</summary>
    public sealed class LimbState
    {
        public LimbType Limb;
        public float Integrity = 1f;   // 1 = pristine, 0 = structurally gone
        public float CutDepthMm;       // how deep a blade reached
        public float BluntDamage;      // 0..1 bruising
        public float BurnLevel;        // 0..1 charring
        public bool Severed;
        public float BleedRate;        // ml/min external bleeding

        public bool IsFunctional
        {
            get { return !Severed && Integrity > 0.15f; }
        }
    }

    /// <summary>State of a single organ (or bone) inside the subject.</summary>
    public sealed class OrganState
    {
        public OrganType Organ;
        public float Health = 1f;      // 1 = intact, 0 = destroyed
        public float BleedRate;        // ml/min internal bleeding

        public bool Destroyed
        {
            get { return Health <= 0f; }
        }
    }

    /// <summary>One entry of the trauma log shown on the medical monitor.</summary>
    public sealed class TraumaEntry
    {
        public float Time;
        public string Weapon = "";
        public LimbType Limb;
        public BodyLayer Layer;
        public OrganType Organ = OrganType.None;
        public string Description = "";
    }

    /// <summary>Outcome of a single hit, consumed by the Unity layer for FX and HUD.</summary>
    public sealed class HitResult
    {
        public bool Hit;
        public LimbType Limb;
        public BodyLayer DeepestLayer = BodyLayer.Skin;
        public OrganType Organ = OrganType.None;
        public float Damage;
        public float BleedAdded;
        public bool BoneFractured;
        public bool Severed;
        public bool Fatal;
        public string Description = "";

        public static HitResult Miss()
        {
            return new HitResult { Hit = false };
        }
    }

    /// <summary>
    /// The whole injury model of one test subject: layered tissue penetration,
    /// organ damage, bleeding, burns, crushing, stretching and dismemberment.
    /// Pure C# on purpose - the Unity layer only feeds it events and draws the result.
    /// </summary>
    public sealed class DamageModel
    {
        public const float TotalBloodMl = 5000f;

        public readonly Dictionary<LimbType, LimbState> Limbs = new Dictionary<LimbType, LimbState>();
        public readonly Dictionary<OrganType, OrganState> Organs = new Dictionary<OrganType, OrganState>();
        public readonly List<TraumaEntry> Trauma = new List<TraumaEntry>();

        public float ExternalBleedPerMin;
        public float InternalBleedPerMin;
        public float Clotting = 0f;      // 0..1, reduces bleeding slowly over time
        public float TotalDamageDealt;

        public DamageModel()
        {
            for (int i = 0; i < Anatomy.AllLimbs.Length; i++)
            {
                LimbType limb = Anatomy.AllLimbs[i];
                Limbs[limb] = new LimbState { Limb = limb };
            }

            for (int i = 1; i < Anatomy.OrganNames.Length; i++)
            {
                OrganType organ = (OrganType)i;
                Organs[organ] = new OrganState { Organ = organ };
            }
        }

        public LimbState Limb(LimbType limb)
        {
            LimbState state;
            if (Limbs.TryGetValue(limb, out state)) return state;
            state = new LimbState { Limb = limb };
            Limbs[limb] = state;
            return state;
        }

        public OrganState Organ(OrganType organ)
        {
            OrganState state;
            if (Organs.TryGetValue(organ, out state)) return state;
            state = new OrganState { Organ = organ };
            Organs[organ] = state;
            return state;
        }

        public bool IsDead
        {
            get { return FatalCause != null; }
        }

        public string FatalCause;

        // ---------------------------------------------------------------- bullets

        /// <summary>
        /// Resolve a projectile that entered the given limb.
        /// </summary>
        /// <param name="limb">Region that was hit.</param>
        /// <param name="weapon">Weapon profile driving energy and penetration.</param>
        /// <param name="organBias">0..1 selector used to pick the organ inside the limb.</param>
        /// <param name="areaFactor">Hit area multiplier (bigger target = more damage).</param>
        public HitResult ApplyBullet(LimbType limb, WeaponProfile weapon, float organBias, float areaFactor)
        {
            LimbState state = Limb(limb);
            HitResult result = new HitResult { Hit = true, Limb = limb };

            if (state.Severed)
            {
                result.Description = "already severed";
                return result;
            }

            float area = MathUtil.Clamp(areaFactor, 0.35f, 2.0f);
            float remaining = weapon.PenetrationMm * area;
            float pool = weapon.Energy * area;

            for (int i = 0; i <= (int)BodyLayer.Bone; i++)
            {
                BodyLayer layer = (BodyLayer)i;
                float cost = BodyLayers.PenetrationCostMm(layer, limb);

                if (remaining >= cost)
                {
                    remaining -= cost;
                    float layerDamage = pool * BodyLayers.EnergyAbsorption(layer);
                    result.Damage += layerDamage;
                    result.DeepestLayer = layer;
                    result.BleedAdded += BodyLayers.BleedContribution(layer);

                    if (layer == BodyLayer.Bone)
                    {
                        // The bone layer is crossed: damage the matching bone organ.
                        OrganType bone = PrimaryBone(limb);
                        if (bone != OrganType.None)
                        {
                            OrganState boneState = Organ(bone);
                            boneState.Health -= layerDamage / 45f;
                            if (boneState.Health <= 0f)
                            {
                                boneState.Health = 0f;
                                state.Integrity -= 0.45f;
                                result.BoneFractured = true;
                                Log(weapon.DisplayName, limb, layer, bone, "fracture");
                            }
                        }
                        // A through-and-through hit weakens the whole limb.
                        state.Integrity -= 0.12f;
                    }
                }
                else
                {
                    // The projectile ran out of energy inside this layer.
                    float partial = pool * BodyLayers.EnergyAbsorption(layer) * 0.55f;
                    result.Damage += partial;
                    result.BleedAdded += BodyLayers.BleedContribution(layer) * 0.4f;
                    result.DeepestLayer = layer;
                    Log(weapon.DisplayName, limb, layer, OrganType.None, DescribeStop(layer, weapon));
                    ApplyBleed(state, result.BleedAdded);
                    result.BleedAdded = 0f;
                    TotalDamageDealt += result.Damage;
                    return result;
                }
            }

            // Reached the organ cavity.
            OrganType organ = PickOrgan(limb, organBias);
            if (organ != OrganType.None)
            {
                OrganState organState = Organ(organ);
                float organDamage = pool * 0.55f;
                organState.Health -= organDamage / 40f;
                result.Organ = organ;
                result.DeepestLayer = BodyLayer.Organ;
                result.Damage += organDamage;
                result.BleedAdded += 60f;
                organState.BleedRate += 90f;
                InternalBleedPerMin += 90f;

                if (organState.Health <= 0f)
                {
                    organState.Health = 0f;
                    result.Fatal = Anatomy.IsVitalOrgan(organ);
                    Log(weapon.DisplayName, limb, BodyLayer.Organ, organ, Anatomy.OrganDeathMessage(organ));
                }
                else
                {
                    Log(weapon.DisplayName, limb, BodyLayer.Organ, organ, "organ trauma");
                }
            }

            ApplyBleed(state, result.BleedAdded);
            TotalDamageDealt += result.Damage;
            CheckSever(state, result);
            return result;
        }

        // ----------------------------------------------------------------- melee

        /// <summary>Blade / saw cut. Deep enough cuts dismember the limb.</summary>
        public HitResult ApplyCut(LimbType limb, float depthMm, WeaponProfile weapon)
        {
            LimbState state = Limb(limb);
            HitResult result = new HitResult { Hit = true, Limb = limb };

            if (state.Severed)
            {
                result.Description = "already severed";
                return result;
            }

            float thickness = BodyLayers.LimbThicknessMm(limb);
            state.CutDepthMm = MathUtil.Min(thickness, state.CutDepthMm + depthMm);
            result.Damage = depthMm * 0.6f;
            TotalDamageDealt += result.Damage;

            float reached = 0f;
            BodyLayer deepest = BodyLayer.Skin;
            for (int i = 0; i <= (int)BodyLayer.Bone; i++)
            {
                BodyLayer layer = (BodyLayer)i;
                float cost = BodyLayers.PenetrationCostMm(layer, limb);
                if (state.CutDepthMm >= reached + cost)
                {
                    reached += cost;
                    deepest = layer;
                }
            }
            result.DeepestLayer = deepest;

            float bleed = 6f + state.CutDepthMm * 0.9f;
            ApplyBleed(state, bleed);
            result.BleedAdded = bleed;

            if (state.CutDepthMm >= thickness * 0.98f)
            {
                Sever(limb, weapon != null ? weapon.DisplayName : "blade");
                result.Severed = true;
                Log(weapon != null ? weapon.DisplayName : "blade", limb, BodyLayer.Bone, OrganType.None, "complete severance");
            }
            else
            {
                Log(weapon != null ? weapon.DisplayName : "blade", limb, deepest, OrganType.None, "incised wound");
            }
            return result;
        }

        /// <summary>Blunt impact (falling props, body checks).</summary>
        public HitResult ApplyBlunt(LimbType limb, float force)
        {
            LimbState state = Limb(limb);
            HitResult result = new HitResult { Hit = true, Limb = limb };

            float scaled = force / 120f;
            state.BluntDamage = MathUtil.Clamp01(state.BluntDamage + scaled);
            state.Integrity -= scaled * 0.5f;
            result.Damage = force;
            TotalDamageDealt += force;

            if (limb == LimbType.Head)
            {
                Organ(OrganType.Brain).Health -= scaled * 0.35f;
                if (Organ(OrganType.Brain).Health <= 0f)
                {
                    Organ(OrganType.Brain).Health = 0f;
                    result.Fatal = true;
                    Log("blunt impact", limb, BodyLayer.Organ, OrganType.Brain, Anatomy.OrganDeathMessage(OrganType.Brain));
                }
            }
            CheckSever(state, result);
            return result;
        }

        /// <summary>Thermal damage from the incinerator.</summary>
        public HitResult ApplyBurn(LimbType limb, float heat)
        {
            return ApplyBurnInternal(limb, heat, true);
        }

        /// <summary>Thermal damage over a whole area (flames) without flooding the trauma log.</summary>
        public HitResult ApplyBurnArea(LimbType[] limbs, float heat)
        {
            HitResult last = null;
            for (int i = 0; i < limbs.Length; i++)
            {
                last = ApplyBurnInternal(limbs[i], heat, false);
            }
            return last;
        }

        private HitResult ApplyBurnInternal(LimbType limb, float heat, bool log)
        {
            LimbState state = Limb(limb);
            HitResult result = new HitResult { Hit = true, Limb = limb };

            state.BurnLevel = MathUtil.Clamp01(state.BurnLevel + heat);
            state.Integrity -= heat * 0.25f;
            result.Damage = heat * 40f;
            TotalDamageDealt += result.Damage;

            float bleed = heat * 12f;
            ApplyBleed(state, bleed);
            result.BleedAdded = bleed;

            if (log) Log("incinerator", limb, BodyLayer.Skin, OrganType.None, "thermal burn");
            CheckSever(state, result);
            return result;
        }

        /// <summary>Hydraulic press / crusher.</summary>
        public HitResult ApplyCrush(LimbType limb, float force)
        {
            LimbState state = Limb(limb);
            HitResult result = new HitResult { Hit = true, Limb = limb };

            state.Integrity -= force / 40f;
            state.BluntDamage = 1f;
            result.Damage = force;
            TotalDamageDealt += force;

            float bleed = 140f;
            ApplyBleed(state, bleed);
            result.BleedAdded = bleed;

            OrganType[] organs = Anatomy.OrgansIn(limb);
            for (int i = 0; i < organs.Length; i++)
            {
                OrganState organ = Organ(organs[i]);
                organ.Health -= 0.6f;
                if (organ.Health <= 0f)
                {
                    organ.Health = 0f;
                    if (Anatomy.IsVitalOrgan(organs[i])) result.Fatal = true;
                    Log("hydraulic press", limb, BodyLayer.Organ, organs[i], Anatomy.OrganDeathMessage(organs[i]));
                }
            }

            CheckSever(state, result);
            return result;
        }

        /// <summary>Winch / rack stretch. ratio 1.0 = resting length.</summary>
        public HitResult ApplyStretch(LimbType limb, float ratio)
        {
            LimbState state = Limb(limb);
            HitResult result = new HitResult { Hit = true, Limb = limb };

            if (ratio <= 1.25f) return result;

            float over = ratio - 1.25f;
            state.Integrity -= over * 1.4f;
            result.Damage = over * 100f;
            TotalDamageDealt += result.Damage;

            float bleed = over * 120f;
            ApplyBleed(state, bleed);
            result.BleedAdded = bleed;

            if (ratio >= 1.85f)
            {
                Sever(limb, "winch");
                result.Severed = true;
                Log("winch", limb, BodyLayer.Bone, OrganType.None, "joint torn apart");
            }
            else
            {
                Log("winch", limb, BodyLayer.Muscle, OrganType.None, "tissue stretching");
            }
            CheckSever(state, result);
            return result;
        }

        // --------------------------------------------------------------- helpers

        public void Sever(LimbType limb, string cause)
        {
            LimbState state = Limb(limb);
            if (state.Severed) return;
            state.Severed = true;
            state.Integrity = 0f;
            state.BleedRate += 400f;
            if (limb == LimbType.Head || limb == LimbType.Neck)
            {
                FatalCause = FatalCause ?? "cervical severance";
            }
            Log(cause ?? "severance", limb, BodyLayer.Bone, OrganType.None, "complete severance");
        }

        private void CheckSever(LimbState state, HitResult result)
        {
            if (!state.Severed && state.Integrity <= 0f)
            {
                Sever(state.Limb, "structural failure");
                result.Severed = true;
            }
        }

        private void ApplyBleed(LimbState state, float amount)
        {
            if (amount <= 0f) return;
            state.BleedRate += amount;
        }

        private static OrganType PrimaryBone(LimbType limb)
        {
            OrganType[] organs = Anatomy.OrgansIn(limb);
            for (int i = 0; i < organs.Length; i++)
            {
                if (organs[i] == OrganType.FemurLeft || organs[i] == OrganType.FemurRight ||
                    organs[i] == OrganType.TibiaLeft || organs[i] == OrganType.TibiaRight ||
                    organs[i] == OrganType.HumerusLeft || organs[i] == OrganType.HumerusRight ||
                    organs[i] == OrganType.RadiusLeft || organs[i] == OrganType.RadiusRight)
                {
                    return organs[i];
                }
            }
            return OrganType.None;
        }

        private static OrganType PickOrgan(LimbType limb, float bias)
        {
            OrganType[] organs = Anatomy.OrgansIn(limb);
            if (organs.Length == 0) return OrganType.None;
            int index = (int)(MathUtil.Clamp01(bias) * (organs.Length - 1) + 0.5f);
            return organs[index];
        }

        private static string DescribeStop(BodyLayer layer, WeaponProfile weapon)
        {
            return "round stopped in " + BodyLayers.Describe(layer).ToLowerInvariant();
        }

        public void Log(string weapon, LimbType limb, BodyLayer layer, OrganType organ, string description)
        {
            TraumaEntry entry = new TraumaEntry
            {
                Weapon = weapon ?? "unknown",
                Limb = limb,
                Layer = layer,
                Organ = organ,
                Description = description ?? ""
            };
            Trauma.Add(entry);
            if (Trauma.Count > 48) Trauma.RemoveAt(0);
        }

        /// <summary>Recompute aggregated bleeding and let the blood clot slowly.</summary>
        public void Tick(float dt)
        {
            float external = 0f;
            for (int i = 0; i < Anatomy.AllLimbs.Length; i++)
            {
                LimbState state = Limb(Anatomy.AllLimbs[i]);
                if (state.Severed) state.BleedRate = MathUtil.Max(state.BleedRate, 400f);
                external += state.BleedRate;
            }

            float internalBleed = 0f;
            foreach (KeyValuePair<OrganType, OrganState> pair in Organs)
            {
                if (pair.Value.Destroyed) continue;
                internalBleed += pair.Value.BleedRate;
            }

            Clotting = MathUtil.Clamp01(Clotting + dt * 0.012f);
            float coagFactor = 1f - Clotting * 0.6f;

            ExternalBleedPerMin = external * coagFactor;
            InternalBleedPerMin = internalBleed * coagFactor;

            // Slow natural healing of minor bruises, but torn tissue never closes.
            for (int i = 0; i < Anatomy.AllLimbs.Length; i++)
            {
                LimbState state = Limb(Anatomy.AllLimbs[i]);
                if (!state.Severed && state.BleedRate > 0f)
                {
                    state.BleedRate = MathUtil.Max(0f, state.BleedRate - dt * 1.5f);
                }
            }
        }
    }
}
