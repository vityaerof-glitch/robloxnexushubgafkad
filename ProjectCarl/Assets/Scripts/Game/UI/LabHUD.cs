using UnityEngine;
using ProjectCarl.Core;

namespace ProjectCarl.Game
{
    /// <summary>
    /// The laboratory HUD: crosshair, weapon readout, event feed and the medical
    /// monitor that shows the live vitals of the test subject.
    /// </summary>
    public class LabHUD : MonoBehaviour
    {
        public bool ShowMonitor = true;
        public bool ShowHelp;
        public float Fps = 60f;

        private float _fpsTimer;
        private int _fpsFrames;
        private Texture2D _panelTexture;
        private GUIStyle _labelStyle;
        private GUIStyle _smallStyle;
        private GUIStyle _titleStyle;
        private GUIStyle _buttonStyle;
        private GUIStyle _boxStyle;

        private void Update()
        {
            _fpsFrames++;
            _fpsTimer += Time.deltaTime;
            if (_fpsTimer >= 0.5f)
            {
                Fps = _fpsFrames / _fpsTimer;
                _fpsFrames = 0;
                _fpsTimer = 0f;
            }

            if (Input.GetKeyDown(KeyCode.M)) ShowMonitor = !ShowMonitor;
            if (Input.GetKeyDown(KeyCode.H)) ShowHelp = !ShowHelp;
            if (Input.GetKeyDown(KeyCode.Escape)) Cursor.visible = true;
            if (Input.GetKeyDown(KeyCode.F1)) Cursor.visible = !Cursor.visible;
        }

        private void EnsureStyles()
        {
            if (_panelTexture == null)
            {
                _panelTexture = new Texture2D(1, 1);
                _panelTexture.SetPixel(0, 0, Color.white);
                _panelTexture.Apply();
            }

            if (_labelStyle != null) return;

            _labelStyle = new GUIStyle(GUI.skin.label);
            _labelStyle.fontSize = 13;
            _labelStyle.normal.textColor = new Color(0.88f, 0.93f, 0.98f);

            _smallStyle = new GUIStyle(GUI.skin.label);
            _smallStyle.fontSize = 11;
            _smallStyle.normal.textColor = new Color(0.68f, 0.76f, 0.84f);

            _titleStyle = new GUIStyle(GUI.skin.label);
            _titleStyle.fontSize = 15;
            _titleStyle.fontStyle = FontStyle.Bold;
            _titleStyle.normal.textColor = new Color(0.35f, 0.85f, 1f);

            _buttonStyle = new GUIStyle(GUI.skin.button);
            _buttonStyle.fontSize = 11;

            _boxStyle = new GUIStyle(GUI.skin.box);
        }

        private void OnGUI()
        {
            EnsureStyles();

            GameManager manager = GameManager.Instance;
            if (manager == null) return;

            DrawCrosshair(manager);
            DrawSubjectCard(manager);
            DrawWeaponCard(manager);
            DrawFeed(manager);
            DrawActions(manager);

            if (ShowMonitor) DrawMonitor(manager);
            if (ShowHelp) DrawHelp();

            DrawDebug(manager);
        }

        private void DrawCrosshair(GameManager manager)
        {
            Vector2 center = new Vector2(Screen.width * 0.5f, Screen.height * 0.5f);
            float size = 7f;
            Color color = new Color(0.85f, 0.95f, 1f, 0.85f);

            DrawRect(new Rect(center.x - size, center.y - 1f, size * 0.6f, 2f), color);
            DrawRect(new Rect(center.x + size * 0.4f, center.y - 1f, size * 0.6f, 2f), color);
            DrawRect(new Rect(center.x - 1f, center.y - size, 2f, size * 0.6f), color);
            DrawRect(new Rect(center.x - 1f, center.y + size * 0.4f, 2f, size * 0.6f), color);

            if (manager.Player != null && manager.Player.HitMarkerTimer > 0f)
            {
                Color hit = new Color(1f, 0.35f, 0.3f, manager.Player.HitMarkerTimer * 4f);
                DrawRect(new Rect(center.x - 10f, center.y - 10f, 6f, 2f), hit);
                DrawRect(new Rect(center.x + 4f, center.y - 10f, 6f, 2f), hit);
                DrawRect(new Rect(center.x - 10f, center.y + 8f, 6f, 2f), hit);
                DrawRect(new Rect(center.x + 4f, center.y + 8f, 6f, 2f), hit);
            }

            if (manager.Player != null && manager.Player.DamageFlash > 0f)
            {
                float alpha = Mathf.Clamp01(manager.Player.DamageFlash);
                DrawRect(new Rect(0f, 0f, Screen.width, Screen.height), new Color(0.6f, 0f, 0f, alpha * 0.28f));
            }
        }

        private void DrawSubjectCard(GameManager manager)
        {
            CarlSubject subject = manager.Subject;
            if (subject == null) return;
            SimulatedSubject sim = subject.Sim;

            Rect rect = new Rect(16f, 16f, 250f, 96f);
            DrawRect(rect, new Color(0.05f, 0.07f, 0.10f, 0.78f));

            GUI.Label(new Rect(rect.x + 10f, rect.y + 6f, 240f, 18f), "SUBJECT " + sim.Id, _titleStyle);
            GUI.Label(new Rect(rect.x + 10f, rect.y + 26f, 240f, 18f), "STATUS: " + sim.StatusLine, _labelStyle);
            GUI.Label(new Rect(rect.x + 10f, rect.y + 44f, 240f, 18f),
                "HR " + Mathf.RoundToInt(sim.Vitals.HeartRate) + " bpm   BP " +
                Mathf.RoundToInt(sim.Vitals.Systolic) + "/" + Mathf.RoundToInt(sim.Vitals.Diastolic), _labelStyle);
            GUI.Label(new Rect(rect.x + 10f, rect.y + 62f, 240f, 18f),
                "BLOOD " + Mathf.RoundToInt(sim.Blood.VolumeMl) + " ml   RESP " +
                Mathf.RoundToInt(sim.Vitals.Respiration) + "/min", _labelStyle);

            DrawBar(new Rect(rect.x + 10f, rect.y + 80f, 230f, 8f), sim.Blood.Fraction, new Color(0.85f, 0.2f, 0.22f));
        }

        private void DrawWeaponCard(GameManager manager)
        {
            PlayerInteractor player = manager.Player;
            if (player == null || player.Current == null) return;

            Rect rect = new Rect(16f, Screen.height - 92f, 300f, 76f);
            DrawRect(rect, new Color(0.05f, 0.07f, 0.10f, 0.78f));

            GUI.Label(new Rect(rect.x + 10f, rect.y + 8f, 280f, 20f), player.Current.Profile.DisplayName.ToUpperInvariant(), _titleStyle);

            string ammo = player.Current.UsesAmmo
                ? player.Current.AmmoInMagazine + " / " + player.Current.Profile.MagazineSize
                : (player.Current.Profile.IsBlade ? "MELEE" : "UNLIMITED");
            GUI.Label(new Rect(rect.x + 10f, rect.y + 30f, 280f, 18f), "AMMO " + ammo, _labelStyle);

            string state = player.Current.Reloading ? "RELOADING" : "READY";
            GUI.Label(new Rect(rect.x + 10f, rect.y + 48f, 280f, 18f), state, _smallStyle);
        }

        private void DrawFeed(GameManager manager)
        {
            Rect rect = new Rect(Screen.width - 330f, 16f, 314f, 150f);
            DrawRect(rect, new Color(0.05f, 0.07f, 0.10f, 0.72f));
            GUI.Label(new Rect(rect.x + 10f, rect.y + 6f, 300f, 18f), "EVENT LOG", _titleStyle);

            int count = Mathf.Min(manager.Feed.Count, 6);
            for (int i = 0; i < count; i++)
            {
                int index = manager.Feed.Count - count + i;
                GUI.Label(new Rect(rect.x + 10f, rect.y + 26f + i * 18f, 300f, 18f), manager.Feed[index], _smallStyle);
            }
        }

        private void DrawActions(GameManager manager)
        {
            float width = 108f;
            float height = 26f;
            float x = (Screen.width - width * 4f) * 0.5f;
            float y = Screen.height - 44f;

            if (GUI.Button(new Rect(x, y, width, height), "NEW SUBJECT", _buttonStyle)) manager.SpawnNewSubject();
            if (GUI.Button(new Rect(x + width, y, width, height), "RESET", _buttonStyle)) manager.ResetSubject();
            if (GUI.Button(new Rect(x + width * 2f, y, width, height), "RAGDOLL", _buttonStyle)) manager.ToggleRagdoll();
            if (GUI.Button(new Rect(x + width * 3f, y, width, height), "PROPS", _buttonStyle)) manager.SpawnProps();

            y -= height + 6f;
            if (GUI.Button(new Rect(x, y, width, height), "PRESS", _buttonStyle)) manager.TriggerPress();
            if (GUI.Button(new Rect(x + width, y, width, height), "INCINERATOR", _buttonStyle)) manager.ToggleIncinerator();
            if (GUI.Button(new Rect(x + width * 2f, y, width, height), "GUILLOTINE", _buttonStyle)) manager.TriggerGuillotine();
            if (GUI.Button(new Rect(x + width * 3f, y, width, height), "WINCH", _buttonStyle)) manager.HookWinch();
        }

        private void DrawMonitor(GameManager manager)
        {
            CarlSubject subject = manager.Subject;
            if (subject == null) return;
            SimulatedSubject sim = subject.Sim;

            Rect rect = new Rect(Screen.width - 330f, 180f, 314f, 420f);
            DrawRect(rect, new Color(0.04f, 0.06f, 0.08f, 0.88f));
            DrawRect(new Rect(rect.x, rect.y, rect.width, 26f), new Color(0.10f, 0.32f, 0.42f, 0.95f));

            GUI.Label(new Rect(rect.x + 10f, rect.y + 5f, 300f, 20f), "MEDICAL MONITOR", _titleStyle);

            float y = rect.y + 34f;
            GUI.Label(new Rect(rect.x + 10f, y, 300f, 18f), "ID: " + sim.Id, _labelStyle); y += 18f;
            GUI.Label(new Rect(rect.x + 10f, y, 300f, 18f), "STATE: " + sim.StatusLine, _labelStyle); y += 20f;

            GUI.Label(new Rect(rect.x + 10f, y, 300f, 18f), "HEART RATE", _smallStyle);
            GUI.Label(new Rect(rect.x + 180f, y, 120f, 18f), Mathf.RoundToInt(sim.Vitals.HeartRate) + " bpm", _labelStyle);
            y += 16f;
            DrawBar(new Rect(rect.x + 10f, y, 290f, 7f), Mathf.Clamp01(sim.Vitals.HeartRate / 180f), new Color(0.95f, 0.35f, 0.35f));
            y += 14f;

            GUI.Label(new Rect(rect.x + 10f, y, 300f, 18f), "BLOOD PRESSURE", _smallStyle);
            GUI.Label(new Rect(rect.x + 180f, y, 120f, 18f),
                Mathf.RoundToInt(sim.Vitals.Systolic) + "/" + Mathf.RoundToInt(sim.Vitals.Diastolic), _labelStyle);
            y += 16f;
            DrawBar(new Rect(rect.x + 10f, y, 290f, 7f), Mathf.Clamp01(sim.Vitals.Systolic / 160f), new Color(0.45f, 0.8f, 1f));
            y += 14f;

            GUI.Label(new Rect(rect.x + 10f, y, 300f, 18f), "CIRCULATING VOLUME", _smallStyle);
            GUI.Label(new Rect(rect.x + 190f, y, 110f, 18f), Mathf.RoundToInt(sim.Blood.VolumeMl) + " ml", _labelStyle);
            y += 16f;
            DrawBar(new Rect(rect.x + 10f, y, 290f, 7f), sim.Blood.Fraction, new Color(0.8f, 0.2f, 0.25f));
            y += 14f;

            GUI.Label(new Rect(rect.x + 10f, y, 300f, 18f), "RESPIRATION", _smallStyle);
            GUI.Label(new Rect(rect.x + 190f, y, 110f, 18f), Mathf.RoundToInt(sim.Vitals.Respiration) + "/min", _labelStyle);
            y += 16f;
            DrawBar(new Rect(rect.x + 10f, y, 290f, 7f), Mathf.Clamp01(sim.Vitals.Respiration / 40f), new Color(0.4f, 0.9f, 0.7f));
            y += 16f;

            GUI.Label(new Rect(rect.x + 10f, y, 300f, 18f), "CONSCIOUSNESS", _smallStyle);
            GUI.Label(new Rect(rect.x + 190f, y, 110f, 18f), Mathf.RoundToInt(sim.Vitals.Consciousness * 100f) + "%", _labelStyle);
            y += 16f;
            DrawBar(new Rect(rect.x + 10f, y, 290f, 7f), sim.Vitals.Consciousness, new Color(0.75f, 0.85f, 1f));
            y += 18f;

            GUI.Label(new Rect(rect.x + 10f, y, 300f, 18f), "NEURO: " + sim.Vitals.NeuroLabel, _labelStyle);
            y += 22f;
            GUI.Label(new Rect(rect.x + 10f, y, 300f, 18f), "EXTERNAL BLEED " + Mathf.RoundToInt(sim.Damage.ExternalBleedPerMin) + " ml/min", _smallStyle);
            y += 16f;
            GUI.Label(new Rect(rect.x + 10f, y, 300f, 18f), "INTERNAL BLEED " + Mathf.RoundToInt(sim.Damage.InternalBleedPerMin) + " ml/min", _smallStyle);
            y += 20f;

            GUI.Label(new Rect(rect.x + 10f, y, 300f, 18f), "TRAUMA LOG", _smallStyle);
            y += 18f;

            int start = Mathf.Max(0, sim.Damage.Trauma.Count - 7);
            for (int i = start; i < sim.Damage.Trauma.Count; i++)
            {
                TraumaEntry entry = sim.Damage.Trauma[i];
                string organ = entry.Organ == OrganType.None ? string.Empty : " [" + Anatomy.OrganName(entry.Organ) + "]";
                GUI.Label(new Rect(rect.x + 10f, y, 300f, 18f),
                    entry.Weapon + " - " + Anatomy.LimbName(entry.Limb) + organ + " - " + entry.Description, _smallStyle);
                y += 16f;
            }
        }

        private void DrawHelp()
        {
            Rect rect = new Rect(Screen.width * 0.5f - 230f, 90f, 460f, 300f);
            DrawRect(rect, new Color(0.04f, 0.06f, 0.08f, 0.9f));
            GUI.Label(new Rect(rect.x + 14f, rect.y + 10f, 430f, 20f), "CONTROLS", _titleStyle);

            string[] lines =
            {
                "WASD - move        SHIFT - sprint        CTRL - crouch",
                "SPACE - jump       LMB - fire            RMB - alternate",
                "1-6 - select tool  R - reload            M - medical monitor",
                "H - help           F1 - unlock cursor    ESC - unlock cursor",
                "",
                "Tools: 9mm pistol / 12ga shotgun / AK-47 / .308 rifle /",
                "        blade (RMB = shallow shave) / physics manipulator (RMB = grab)",
                "",
                "Sandbox buttons: new subject, reset, ragdoll, props,",
                "press, incinerator, guillotine, winch.",
                "",
                "Damage model: every projectile walks the tissue stack",
                "(skin > dermis > fat > muscle > bone > organ). Penetrating",
                "power decides how deep it gets, so a .308 reaches the",
                "heart and a 9mm stops in the thigh muscle.",
                "",
                "Press Z for survival protocol (hostile CARLs)."
            };

            for (int i = 0; i < lines.Length; i++)
            {
                GUI.Label(new Rect(rect.x + 14f, rect.y + 34f + i * 15f, 430f, 16f), lines[i], _smallStyle);
            }
        }

        private void DrawDebug(GameManager manager)
        {
            string mode = manager.CurrentMode == GameManager.Mode.Survival
                ? "SURVIVAL - WAVE " + manager.Wave + " (" + manager.Enemies.Count + " alive)"
                : "SANDBOX";
            GUI.Label(new Rect(16f, Screen.height - 116f, 420f, 18f), mode, _labelStyle);
            GUI.Label(new Rect(Screen.width - 180f, Screen.height - 24f, 170f, 18f),
                Mathf.RoundToInt(Fps) + " fps", _smallStyle);
            GUI.Label(new Rect(Screen.width - 180f, Screen.height - 108f, 170f, 18f),
                "TECH HP " + Mathf.RoundToInt(manager.Player != null ? manager.Player.Health : 0f), _smallStyle);
        }

        private void DrawBar(Rect rect, float value, Color color)
        {
            DrawRect(rect, new Color(0.12f, 0.14f, 0.18f, 0.9f));
            Rect fill = new Rect(rect.x, rect.y, rect.width * Mathf.Clamp01(value), rect.height);
            DrawRect(fill, color);
        }

        private void DrawRect(Rect rect, Color color)
        {
            Color previous = GUI.color;
            GUI.color = color;
            GUI.DrawTexture(rect, _panelTexture);
            GUI.color = previous;
        }
    }
}
