using System.Collections.Generic;
using UnityEngine;
using ProjectCarl.Core;

namespace ProjectCarl.Game
{
    /// <summary>
    /// Wires the whole experience together: builds the lab, the technician, the toolbelt
    /// and the test subject, and runs the sandbox / survival loop.
    /// </summary>
    public class GameManager : MonoBehaviour
    {
        public enum Mode
        {
            Sandbox = 0,
            Survival = 1
        }

        public static GameManager Instance;

        public Mode CurrentMode = Mode.Sandbox;
        public LabBuilder Lab;
        public CarlSubject Subject;
        public PlayerInteractor Player;
        public LabHUD Hud;
        public PropSpawner Spawner;

        public readonly List<CarlSubject> Enemies = new List<CarlSubject>();
        public readonly List<string> Feed = new List<string>();

        public int Wave;
        public float WaveTimer;
        public float RespawnTimer;
        public int ExperimentCount;

        private void Awake()
        {
            Instance = this;
        }

        public void Build()
        {
            SetupEnvironment();

            GameObject labGo = new GameObject("TheLab");
            labGo.transform.SetParent(transform, false);
            Lab = labGo.AddComponent<LabBuilder>();
            Lab.Build();

            GameObject spawnerGo = new GameObject("PropSpawner");
            spawnerGo.transform.SetParent(transform, false);
            Spawner = spawnerGo.AddComponent<PropSpawner>();
            Spawner.Root = Lab.PropRoot;

            BuildPlayer();

            Subject = CarlSubject.Create(new Vector3(0f, 0f, 3.5f), transform, "CARL-01", false);

            GameObject uiGo = new GameObject("ProjectCarlHUD");
            uiGo.transform.SetParent(transform, false);
            Hud = uiGo.AddComponent<LabHUD>();

            Log("Subject CARL-01 ready. Sandbox online.");
        }

        private void SetupEnvironment()
        {
            RenderSettings.ambientLight = new Color(0.22f, 0.24f, 0.28f);
            RenderSettings.fog = true;
            RenderSettings.fogColor = new Color(0.16f, 0.18f, 0.21f);
            RenderSettings.fogMode = FogMode.Linear;
            RenderSettings.fogStartDistance = 25f;
            RenderSettings.fogEndDistance = 90f;
        }

        private void BuildPlayer()
        {
            GameObject playerGo = new GameObject("Technician");
            playerGo.transform.position = new Vector3(0f, 0.3f, -6f);
            playerGo.transform.SetParent(transform, false);

            CharacterController controller = playerGo.AddComponent<CharacterController>();
            controller.height = 1.8f;
            controller.radius = 0.32f;
            controller.center = new Vector3(0f, 0.9f, 0f);
            controller.stepOffset = 0.35f;

            PlayerController pc = playerGo.AddComponent<PlayerController>();
            PlayerInteractor pi = playerGo.AddComponent<PlayerInteractor>();
            Player = pi;

            GameObject cameraGo = new GameObject("PlayerCamera");
            cameraGo.transform.SetParent(playerGo.transform, false);
            cameraGo.transform.localPosition = new Vector3(0f, 1.62f, 0f);
            Camera camera = cameraGo.AddComponent<Camera>();
            camera.nearClipPlane = 0.02f;
            camera.farClipPlane = 250f;
            cameraGo.AddComponent<AudioListener>();

            GameObject muzzle = new GameObject("Muzzle");
            muzzle.transform.SetParent(cameraGo.transform, false);
            muzzle.transform.localPosition = new Vector3(0.24f, -0.17f, 0.5f);

            pc.Build(camera, pi);
            pi.Build(camera, pc);
            pi.Manager = this;

            WeaponProfile[] loadout = WeaponProfile.DefaultLoadout();
            for (int i = 0; i < loadout.Length; i++)
            {
                WeaponProfile profile = loadout[i];
                GameObject weaponGo = new GameObject("Tool_" + profile.Id);
                weaponGo.transform.SetParent(playerGo.transform, false);

                WeaponBase weapon;
                if (profile.IsBlade)
                {
                    BladeTool blade = weaponGo.AddComponent<BladeTool>();
                    blade.Build(profile);
                    weapon = blade;
                }
                else if (profile.Id == "physicsgun")
                {
                    PhysicsGun gun = weaponGo.AddComponent<PhysicsGun>();
                    gun.Build(profile, muzzle.transform);
                    weapon = gun;
                }
                else
                {
                    HitscanWeapon gun = weaponGo.AddComponent<HitscanWeapon>();
                    gun.Build(profile, muzzle.transform);
                    weapon = gun;
                }
                pi.AddWeapon(weapon);
            }
        }

        // ------------------------------------------------------------- sandbox

        public void Log(string message)
        {
            if (string.IsNullOrEmpty(message)) return;
            Feed.Add(message);
            while (Feed.Count > 40) Feed.RemoveAt(0);
            Debug.Log("[ProjectCarl] " + message);
        }

        public void SpawnNewSubject()
        {
            if (Subject != null) Destroy(Subject.gameObject);
            Vector3 position = new Vector3(Random.Range(-3f, 3f), 0f, Random.Range(-1f, 6f));
            Subject = CarlSubject.Create(position, transform, "CARL-" + (ExperimentCount + 1).ToString("00"), false);
            ExperimentCount++;
            Log("New subject " + Subject.Sim.Id + " spawned.");
        }

        public void ResetSubject()
        {
            if (Subject == null)
            {
                SpawnNewSubject();
                return;
            }
            Subject.ResetSubject();
            BloodFx.ClearPools();
            Log("Subject reset to baseline.");
        }

        public void ToggleRagdoll()
        {
            if (Subject == null) return;
            if (Subject.Rig.IsRagdoll)
            {
                Subject.ResetSubject();
                Log("Subject returned to the rig.");
            }
            else
            {
                Subject.EnableRagdoll();
                Log("Restraints released - ragdoll active.");
            }
        }

        public void SpawnProps()
        {
            if (Spawner == null || Player == null || Player.Eye == null) return;
            int count = 0;
            for (int i = 0; i < 6; i++)
            {
                Vector3 point = Player.Eye.position + Player.Eye.forward * 6f;
                RaycastHit hit;
                if (Physics.Raycast(Player.Eye.position, Player.Eye.forward, out hit, 30f))
                {
                    point = hit.point + hit.normal * 0.6f;
                }
                point += new Vector3(Random.Range(-1.5f, 1.5f), 0f, Random.Range(-1.5f, 1.5f));
                Spawner.SpawnRandom(point);
                count++;
            }
            Log(count + " props deployed.");
        }

        public void TriggerPress()
        {
            if (Lab == null || Lab.Press == null) return;
            Lab.Press.Trigger();
            Log("Hydraulic press engaged.");
        }

        public void ToggleIncinerator()
        {
            if (Lab == null || Lab.Burner == null) return;
            Lab.Burner.Toggle();
            Log(Lab.Burner.Active ? "Incinerator lit." : "Incinerator off.");
        }

        public void TriggerGuillotine()
        {
            if (Lab == null || Lab.Chopper == null) return;
            Lab.Chopper.Trigger();
            Log("Guillotine released.");
        }

        public void HookWinch()
        {
            if (Lab == null || Lab.Rack == null || Subject == null) return;
            LimbType limb = MostDamagedLimb();
            Lab.Rack.Attach(Subject, limb);
        }

        private LimbType MostDamagedLimb()
        {
            LimbType worst = LimbType.LeftUpperArm;
            float worstValue = -1f;
            for (int i = 0; i < Anatomy.AllLimbs.Length; i++)
            {
                LimbType limb = Anatomy.AllLimbs[i];
                if (limb == LimbType.Head || limb == LimbType.Torso) continue;
                LimbState state = Subject.Sim.Damage.Limb(limb);
                float value = state.BleedRate + (1f - state.Integrity) * 40f;
                if (value > worstValue)
                {
                    worstValue = value;
                    worst = limb;
                }
            }
            return worst;
        }

        // ------------------------------------------------------------- survival

        public void ToggleMode()
        {
            CurrentMode = CurrentMode == Mode.Sandbox ? Mode.Survival : Mode.Sandbox;
            if (CurrentMode == Mode.Survival)
            {
                Wave = 0;
                WaveTimer = 3f;
                ClearEnemies();
                Log("Survival protocol: hostile CARLs inbound.");
            }
            else
            {
                ClearEnemies();
                Log("Sandbox protocol restored.");
            }
        }

        private void ClearEnemies()
        {
            for (int i = 0; i < Enemies.Count; i++)
            {
                if (Enemies[i] != null) Destroy(Enemies[i].gameObject);
            }
            Enemies.Clear();
        }

        private void Update()
        {
            if (Input.GetKeyDown(KeyCode.Z)) ToggleMode();

            if (Player != null && Player.IsDead)
            {
                RespawnTimer -= Time.deltaTime;
                if (RespawnTimer <= 0f)
                {
                    Player.Respawn();
                    RespawnTimer = 3f;
                }
            }

            if (CurrentMode == Mode.Survival) SurvivalTick();
        }

        private void SurvivalTick()
        {
            for (int i = Enemies.Count - 1; i >= 0; i--)
            {
                if (Enemies[i] == null)
                {
                    Enemies.RemoveAt(i);
                    continue;
                }
                if (Enemies[i].Sim.Dead) Enemies.RemoveAt(i);
            }

            if (Enemies.Count == 0)
            {
                WaveTimer -= Time.deltaTime;
                if (WaveTimer <= 0f)
                {
                    Wave++;
                    int count = Mathf.Min(2 + Wave, 8);
                    for (int i = 0; i < count; i++) SpawnEnemy(Wave > 1 && i % 2 == 0);
                    Log("Wave " + Wave + " - " + count + " hostile subjects.");
                    WaveTimer = 12f;
                }
            }
        }

        private void SpawnEnemy(bool zombie)
        {
            float angle = Random.Range(0f, Mathf.PI * 2f);
            float radius = Random.Range(8f, 15f);
            Vector3 position = new Vector3(Mathf.Cos(angle) * radius, 0f, Mathf.Sin(angle) * radius);

            CarlSubject subject = CarlSubject.Create(position, transform, "HOSTILE-" + (Enemies.Count + 1), zombie);
            CarlAI ai = subject.gameObject.AddComponent<CarlAI>();
            ai.Build(subject, zombie);
            Enemies.Add(subject);
        }
    }
}
