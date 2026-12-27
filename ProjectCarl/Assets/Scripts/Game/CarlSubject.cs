using System.Collections.Generic;
using UnityEngine;
using ProjectCarl.Core;

namespace ProjectCarl.Game
{
    /// <summary>
    /// The test subject. Owns the visual rig and the simulation state and connects them:
    /// every hit is pushed into the layered damage model and the result is turned into
    /// blood, wounds, dismemberment and ragdoll reactions.
    /// </summary>
    public class CarlSubject : MonoBehaviour
    {
        public CarlRig Rig;
        public SimulatedSubject Sim = new SimulatedSubject();
        public bool Zombie;

        private Material _skinTemplate;
        private readonly Dictionary<LimbType, Material> _materials = new Dictionary<LimbType, Material>();
        private readonly Dictionary<LimbType, Transform> _limbTransforms = new Dictionary<LimbType, Transform>();
        private float _poolTimer;
        private float _poseTime;
        private bool _ragdollTriggered;

        private static readonly Color SkinColor = new Color(0.78f, 0.78f, 0.80f);
        private static readonly Color CharColor = new Color(0.12f, 0.10f, 0.10f);

        public static CarlSubject Create(Vector3 position, Transform parent, string id, bool zombie)
        {
            GameObject go = new GameObject(zombie ? "CarlZombie" : "Carl");
            go.transform.position = position;
            if (parent != null) go.transform.SetParent(parent, false);
            CarlSubject subject = go.AddComponent<CarlSubject>();
            subject.Zombie = zombie;
            subject.Sim.Id = id;
            subject.Build();
            return subject;
        }

        public void Build()
        {
            _skinTemplate = MaterialFactory.CreateLit(SkinColor, 0.35f, 0f);

            GameObject rigGo = new GameObject("Rig");
            rigGo.transform.SetParent(transform, false);
            Rig = rigGo.AddComponent<CarlRig>();
            Rig.Build(rigGo.transform, _skinTemplate);

            foreach (LimbType limb in Anatomy.AllLimbs)
            {
                Transform part = Rig.Part(limb);
                if (part == null) continue;
                _limbTransforms[limb] = part;
                MeshRenderer renderer = part.GetComponent<MeshRenderer>();
                if (renderer == null) continue;
                Material instance = new Material(_skinTemplate);
                renderer.material = instance;
                _materials[limb] = instance;
            }

            BloodFx.Ensure(transform);
        }

        private void Update()
        {
            float dt = Time.deltaTime;
            Sim.Tick(dt * SimulatedSubject.TimeScale);

            if (!Rig.IsRagdoll && !Sim.Dead)
            {
                _poseTime += dt;
                Rig.ApplyStandingPose(_poseTime);
            }
            else if (!Rig.IsRagdoll && Sim.Dead)
            {
                Rig.EnableRagdoll();
            }

            UpdateCharring();
            UpdateBloodPools(dt);
        }

        // ------------------------------------------------------------------ damage

        public HitResult ApplyBullet(Vector3 point, Vector3 normal, WeaponProfile profile, float organBias)
        {
            LimbType limb = LimbAt(point);
            HitResult result = Sim.Damage.ApplyBullet(limb, profile, organBias, 1f);
            if (!result.Hit) return result;

            float severity = Mathf.Clamp(result.Damage / 90f, 0.15f, 1.5f);
            BloodFx.Spray(point, normal, severity);
            BloodFx.Wound(PartOf(limb), LocalPointOf(PartOf(limb), point), severity);

            if (result.Severed) CutLimb(limb);
            if (result.Damage > 55f && !_ragdollTriggered)
            {
                _ragdollTriggered = true;
                Rig.EnableRagdoll();
            }
            return result;
        }

        public HitResult ApplyCut(Vector3 point, Vector3 normal, WeaponProfile profile)
        {
            LimbType limb = LimbAt(point);
            float depth = profile != null ? profile.BladeCutMmPerSecond * 0.22f : 6f;
            HitResult result = Sim.Damage.ApplyCut(limb, depth, profile);
            if (!result.Hit) return result;

            BloodFx.Spray(point, normal, 0.6f);
            BloodFx.Wound(PartOf(limb), LocalPointOf(PartOf(limb), point), 0.4f);
            if (result.Severed) CutLimb(limb);
            return result;
        }

        public HitResult ApplyBurn(float heat)
        {
            HitResult result = Sim.Damage.ApplyBurnArea(Anatomy.AllLimbs, heat);
            Sim.Damage.Log("incinerator", LimbType.Torso, BodyLayer.Skin, OrganType.None, "thermal burn");
            return result;
        }

        public HitResult ApplyCrush(float force)
        {
            LimbType limb = LimbAt(CrushPoint);
            HitResult result = Sim.Damage.ApplyCrush(limb, force);
            if (result.Severed) CutLimb(limb);
            Rig.EnableRagdoll();
            return result;
        }

        public HitResult ApplyStretch(LimbType limb, float ratio)
        {
            HitResult result = Sim.Damage.ApplyStretch(limb, ratio);
            if (result.Severed) CutLimb(limb);
            return result;
        }

        public void CutLimb(LimbType limb)
        {
            Rig.SeverLimb(limb);
            Transform parent = PartOf(limb);
            if (parent == null) return;
            BloodFx.Wound(parent, Vector3.zero, 1.2f);
            BloodFx.Spray(parent.position, Vector3.up, 1.4f);
        }

        // ------------------------------------------------------------------ state

        public Transform PartOf(LimbType limb)
        {
            Transform part;
            return _limbTransforms.TryGetValue(limb, out part) ? part : null;
        }

        public Vector3 CrushPoint = Vector3.zero;

        /// <summary>Find the limb that covers a world position (used by machinery).</summary>
        public LimbType LimbAt(Vector3 worldPoint)
        {
            float best = float.MaxValue;
            LimbType bestLimb = LimbType.Torso;
            foreach (KeyValuePair<LimbType, Transform> pair in _limbTransforms)
            {
                Vector3 position = pair.Value.position;
                float distance = (position - worldPoint).sqrMagnitude;
                if (distance < best)
                {
                    best = distance;
                    bestLimb = pair.Key;
                }
            }
            return bestLimb;
        }

        public void EnableRagdoll()
        {
            _ragdollTriggered = true;
            Rig.EnableRagdoll();
        }

        public void ResetSubject()
        {
            Sim = new SimulatedSubject { Id = Sim.Id };
            _ragdollTriggered = false;

            if (Rig != null && Rig.Container != null)
            {
                Destroy(Rig.Container.gameObject);
            }

            GameObject rigGo = new GameObject("Rig");
            rigGo.transform.SetParent(transform, false);
            Rig = rigGo.AddComponent<CarlRig>();
            Rig.Build(rigGo.transform, _skinTemplate);

            _limbTransforms.Clear();
            _materials.Clear();
            foreach (LimbType limb in Anatomy.AllLimbs)
            {
                Transform part = Rig.Part(limb);
                if (part == null) continue;
                _limbTransforms[limb] = part;
                MeshRenderer renderer = part.GetComponent<MeshRenderer>();
                if (renderer == null) continue;
                Material instance = new Material(_skinTemplate);
                renderer.material = instance;
                _materials[limb] = instance;
            }
            BloodFx.ClearPools();
        }

        public float BloodLostMl
        {
            get { return DamageModel.TotalBloodMl - Sim.Blood.VolumeMl; }
        }

        // ------------------------------------------------------------------- fx

        private void UpdateCharring()
        {
            for (int i = 0; i < Anatomy.AllLimbs.Length; i++)
            {
                LimbType limb = Anatomy.AllLimbs[i];
                Material material;
                if (!_materials.TryGetValue(limb, out material)) continue;
                float burn = Sim.Damage.Limb(limb).BurnLevel;
                Color color = Color.Lerp(SkinColor, CharColor, Mathf.Clamp01(burn));
                if (material.HasProperty("_BaseColor")) material.SetColor("_BaseColor", color);
                if (material.HasProperty("_Color")) material.SetColor("_Color", color);
            }
        }

        private void UpdateBloodPools(float dt)
        {
            if (Sim.Damage.ExternalBleedPerMin < 25f) return;
            _poolTimer -= dt;
            if (_poolTimer > 0f) return;
            _poolTimer = 0.35f;

            LimbType worst = LimbType.Torso;
            float worstRate = 0f;
            for (int i = 0; i < Anatomy.AllLimbs.Length; i++)
            {
                LimbState state = Sim.Damage.Limb(Anatomy.AllLimbs[i]);
                if (state.BleedRate > worstRate)
                {
                    worstRate = state.BleedRate;
                    worst = Anatomy.AllLimbs[i];
                }
            }
            if (worstRate <= 0f) return;

            Transform part = PartOf(worst);
            if (part == null) return;

            Vector3 origin = part.position + Vector3.up * 0.2f;
            RaycastHit hit;
            Vector3 point = origin;
            if (Physics.Raycast(origin, Vector3.down, out hit, 30f))
            {
                point = hit.point;
            }
            BloodFx.Pool(point + Vector3.up * 0.01f, worstRate * 0.02f);
        }

        private static Vector3 LocalPointOf(Transform part, Vector3 worldPoint)
        {
            if (part == null) return Vector3.zero;
            return part.InverseTransformPoint(worldPoint);
        }
    }
}
