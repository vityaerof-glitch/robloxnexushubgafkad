using System.Collections.Generic;
using UnityEngine;
using ProjectCarl.Core;

namespace ProjectCarl.Game
{
    /// <summary>
    /// Holds the toolbelt, routes the combat input and keeps the technician alive.
    /// The interactor is intentionally dumb: every tool decides what a trigger pull means.
    /// </summary>
    public class PlayerInteractor : MonoBehaviour
    {
        public Camera Eye;
        public PlayerController Controller;
        public GameManager Manager;

        public readonly List<WeaponBase> Weapons = new List<WeaponBase>();
        public int CurrentIndex;

        public float Health = 100f;
        public bool IsDead;
        public float DamageFlash;
        public float HitMarkerTimer;
        public string LastHitText = "";

        private float _recoil;

        public WeaponBase Current
        {
            get
            {
                if (CurrentIndex < 0 || CurrentIndex >= Weapons.Count) return null;
                return Weapons[CurrentIndex];
            }
        }

        public void Build(Camera camera, PlayerController controller)
        {
            Eye = camera;
            Controller = controller;
        }

        public void AddWeapon(WeaponBase weapon)
        {
            if (weapon == null) return;
            Weapons.Add(weapon);
        }

        private void Update()
        {
            float dt = Time.deltaTime;

            for (int i = 0; i < Weapons.Count; i++)
            {
                if (Weapons[i] != null) Weapons[i].Tick(dt);
            }

            for (int i = 0; i < Weapons.Count && i < 9; i++)
            {
                if (Input.GetKeyDown((KeyCode)((int)KeyCode.Alpha1 + i))) CurrentIndex = i;
            }

            float scroll = Input.GetAxis("Mouse ScrollWheel");
            if (Mathf.Abs(scroll) > 0.01f && Weapons.Count > 0)
            {
                int step = scroll > 0f ? 1 : -1;
                CurrentIndex = (CurrentIndex + step + Weapons.Count) % Weapons.Count;
            }

            WeaponBase weapon = Current;
            if (weapon != null)
            {
                if (Input.GetMouseButton(0)) weapon.Fire(this);
                if (Input.GetMouseButtonDown(1)) AltFire();
                if (Input.GetKeyDown(KeyCode.R)) weapon.StartReload(this);
            }

            if (DamageFlash > 0f) DamageFlash = Mathf.Max(0f, DamageFlash - dt * 1.6f);
            if (HitMarkerTimer > 0f) HitMarkerTimer = Mathf.Max(0f, HitMarkerTimer - dt);

            _recoil = Mathf.MoveTowards(_recoil, 0f, dt * 16f);
            if (Controller != null) Controller.RecoilOffset = _recoil;
        }

        public void AltFire()
        {
            PhysicsGun gun = Current as PhysicsGun;
            if (gun != null)
            {
                gun.AltFire(this);
                return;
            }
            BladeTool blade = Current as BladeTool;
            if (blade != null) blade.AltFire(this);
        }

        public void AddRecoil(float amount)
        {
            _recoil = Mathf.Min(14f, _recoil + amount);
        }

        public void NotifyHit(HitResult result)
        {
            if (result == null || !result.Hit) return;
            HitMarkerTimer = 0.25f;
            LastHitText = Describe(result);
            if (Manager != null) Manager.Log(LastHitText);
        }

        public static string Describe(HitResult result)
        {
            string organ = result.Organ == OrganType.None ? string.Empty : " / " + Anatomy.OrganName(result.Organ);
            string layer = BodyLayers.Describe(result.DeepestLayer);
            return Anatomy.LimbName(result.Limb) + " - " + layer + organ;
        }

        public void TakeDamage(float amount, string source)
        {
            if (IsDead) return;
            Health = Mathf.Max(0f, Health - amount);
            DamageFlash = Mathf.Min(1f, DamageFlash + amount / 45f);
            if (Manager != null) Manager.Log("Technician hit (" + source + ") -" + Mathf.RoundToInt(amount));
            if (Health <= 0f)
            {
                IsDead = true;
                if (Manager != null) Manager.Log("TECHNICIAN DOWN - respawning");
            }
        }

        public void Respawn()
        {
            Health = 100f;
            IsDead = false;
            DamageFlash = 0f;
            transform.position = new Vector3(0f, 0.4f, -6f);
            Vector3 look = transform.rotation.eulerAngles;
            transform.rotation = Quaternion.Euler(0f, look.y, 0f);
        }
    }
}
