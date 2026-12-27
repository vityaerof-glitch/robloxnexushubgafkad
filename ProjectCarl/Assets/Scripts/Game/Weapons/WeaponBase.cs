using UnityEngine;

namespace ProjectCarl.Game
{
    /// <summary>Base class for every tool the technician can pick up.</summary>
    public abstract class WeaponBase : MonoBehaviour
    {
        public Core.WeaponProfile Profile;
        public int AmmoInMagazine;
        public float Cooldown;
        public bool Reloading;
        public float ReloadTimer;

        public virtual bool UsesAmmo
        {
            get { return !Profile.IsBlade && Profile.Category == "Firearm"; }
        }

        public bool CanFire
        {
            get { return Cooldown <= 0f && !Reloading && (!UsesAmmo || AmmoInMagazine > 0); }
        }

        public virtual void Tick(float dt)
        {
            if (Cooldown > 0f) Cooldown -= dt;
            if (Reloading)
            {
                ReloadTimer -= dt;
                if (ReloadTimer <= 0f)
                {
                    Reloading = false;
                    FinishReload();
                }
            }
        }

        public virtual bool Fire(PlayerInteractor owner)
        {
            if (!CanFire) return false;
            Cooldown = 60f / Mathf.Max(1f, Profile.RoundsPerMinute);
            if (UsesAmmo) AmmoInMagazine = Mathf.Max(0, AmmoInMagazine - 1);
            return true;
        }

        public virtual void StartReload(PlayerInteractor owner)
        {
            if (!UsesAmmo || Reloading) return;
            if (AmmoInMagazine >= Profile.MagazineSize) return;
            Reloading = true;
            ReloadTimer = Profile.ReloadSeconds;
        }

        protected virtual void FinishReload()
        {
            AmmoInMagazine = Profile.MagazineSize;
        }
    }
}
