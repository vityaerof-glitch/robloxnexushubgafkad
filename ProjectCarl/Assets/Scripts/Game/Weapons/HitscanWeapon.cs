using UnityEngine;
using ProjectCarl.Core;

namespace ProjectCarl.Game
{
    /// <summary>
    /// Hitscan firearm. Pellets are spread inside the cone, every pellet resolves
    /// through the layered damage model, so a .308 really does punch through a femur.
    /// </summary>
    public class HitscanWeapon : WeaponBase
    {
        public Transform Muzzle;
        public Light FlashLight;
        public GameObject FlashParticle;

        private LineRenderer _tracer;
        private float _tracerTimer;

        public void Build(WeaponProfile profile, Transform muzzle)
        {
            Profile = profile;
            AmmoInMagazine = profile.MagazineSize;
            Muzzle = muzzle;

            GameObject tracerGo = new GameObject("Tracer");
            tracerGo.transform.SetParent(transform, false);
            _tracer = tracerGo.AddComponent<LineRenderer>();
            _tracer.useWorldSpace = true;
            _tracer.positionCount = 2;
            _tracer.startWidth = 0.012f;
            _tracer.endWidth = 0.006f;
            _tracer.numCapVertices = 0;
            Material tracerMaterial = MaterialFactory.CreateUnlit(new Color(1f, 0.85f, 0.45f, 0.85f));
            _tracer.material = tracerMaterial;
            _tracer.enabled = false;

            if (FlashLight == null)
            {
                GameObject flash = new GameObject("MuzzleFlash");
                flash.transform.SetParent(muzzle != null ? muzzle : transform, false);
                flash.transform.localPosition = new Vector3(0f, 0f, 0.4f);
                FlashLight = flash.AddComponent<Light>();
                FlashLight.type = LightType.Point;
                FlashLight.range = 6f;
                FlashLight.intensity = 0f;
                FlashLight.color = new Color(1f, 0.85f, 0.55f);
            }
        }

        public override bool Fire(PlayerInteractor owner)
        {
            if (!base.Fire(owner)) return false;

            Camera cam = owner.Eye;
            if (cam == null) return false;
            Transform camTransform = cam.transform;
            Vector3 origin = camTransform.position;
            Vector3 forward = camTransform.forward;

            for (int i = 0; i < Mathf.Max(1, Profile.Pellets); i++)
            {
                Vector3 direction = ApplySpread(forward, Profile.SpreadDegrees);
                ResolveShot(owner, origin, direction);
            }

            if (FlashLight != null) FlashLight.intensity = 4f;
            owner.AddRecoil(Profile.Id == "rifle308" ? 2.4f : (Profile.Id == "shotgun12" ? 3.2f : 1.4f));
            return true;
        }

        private void ResolveShot(PlayerInteractor owner, Vector3 origin, Vector3 direction)
        {
            RaycastHit hit;
            float distance = 120f;
            Vector3 endPoint = origin + direction * distance;

            if (Physics.Raycast(origin, direction, out hit, distance, ~0, QueryTriggerInteraction.Ignore))
            {
                endPoint = hit.point;
                CarlSubject subject = hit.collider.GetComponentInParent<CarlSubject>();
                if (subject != null && !subject.Sim.Dead)
                {
                    float organBias = Random.value;
                    HitResult result = subject.ApplyBullet(hit.point, hit.normal, Profile, organBias);
                    owner.NotifyHit(result);
                }
                else
                {
                    MaterialFactory.SpawnImpact(hit.point, hit.normal);
                }
            }

            if (_tracer != null)
            {
                _tracer.enabled = true;
                _tracerTimer = 0.05f;
                _tracer.SetPosition(0, Muzzle != null ? Muzzle.position : origin);
                _tracer.SetPosition(1, endPoint);
            }
        }

        private static Vector3 ApplySpread(Vector3 forward, float spreadDegrees)
        {
            if (spreadDegrees <= 0f) return forward;
            Vector2 disc = Random.insideUnitCircle * Mathf.Tan(spreadDegrees * Mathf.Deg2Rad);
            Vector3 right = Vector3.Cross(Vector3.up, forward).normalized;
            if (right.sqrMagnitude < 0.001f) right = Vector3.right;
            Vector3 up = Vector3.Cross(forward, right).normalized;
            return (forward + right * disc.x + up * disc.y).normalized;
        }

        public override void Tick(float dt)
        {
            base.Tick(dt);
            if (FlashLight != null && FlashLight.intensity > 0f)
            {
                FlashLight.intensity = Mathf.Max(0f, FlashLight.intensity - dt * 22f);
            }
            if (_tracerTimer > 0f)
            {
                _tracerTimer -= dt;
                if (_tracerTimer <= 0f && _tracer != null) _tracer.enabled = false;
            }
        }
    }
}
