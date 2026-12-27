using UnityEngine;
using ProjectCarl.Core;

namespace ProjectCarl.Game
{
    /// <summary>
    /// Cutting tool. Every swing removes a slice of tissue: skin first, then fat,
    /// then muscle and finally bone, which is where limbs come apart.
    /// </summary>
    public class BladeTool : WeaponBase
    {
        public float Reach = 0.85f;
        public float Radius = 0.22f;

        public void Build(WeaponProfile profile)
        {
            Profile = profile;
            AmmoInMagazine = 0;
        }

        public override bool Fire(PlayerInteractor owner)
        {
            if (!base.Fire(owner)) return false;

            Camera cam = owner.Eye;
            if (cam == null) return false;

            Vector3 origin = cam.transform.position;
            Vector3 direction = cam.transform.forward;

            RaycastHit[] hits = Physics.SphereCastAll(origin, Radius, direction, Reach, ~0, QueryTriggerInteraction.Ignore);
            for (int i = 0; i < hits.Length; i++)
            {
                CarlSubject subject = hits[i].collider.GetComponentInParent<CarlSubject>();
                if (subject == null) continue;
                if (subject.Sim.Dead) continue;

                HitResult result = subject.ApplyCut(hits[i].point, hits[i].normal, Profile);
                owner.NotifyHit(result);
            }
            return true;
        }

        public void AltFire(PlayerInteractor owner)
        {
            // Secondary action: a quick, shallow shave instead of a deep cut.
            if (!CanFire) return;
            Cooldown = 60f / Mathf.Max(1f, Profile.RoundsPerMinute);
            Camera cam = owner.Eye;
            if (cam == null) return;

            RaycastHit hit;
            if (!Physics.Raycast(cam.transform.position, cam.transform.forward, out hit, Reach + 0.2f)) return;
            CarlSubject subject = hit.collider.GetComponentInParent<CarlSubject>();
            if (subject == null) return;

            WeaponProfile shallow = new WeaponProfile
            {
                Id = Profile.Id,
                DisplayName = Profile.DisplayName,
                BladeCutMmPerSecond = Profile.BladeCutMmPerSecond * 0.35f
            };
            owner.NotifyHit(subject.ApplyCut(hit.point, hit.normal, shallow));
        }
    }
}
