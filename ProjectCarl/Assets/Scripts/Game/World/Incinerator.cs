using UnityEngine;

namespace ProjectCarl.Game
{
    /// <summary>
    /// Incinerator. Everything inside the flame cone chars over time, the skin turns
    /// to carbon and the subject eventually stops moving for good.
    /// </summary>
    public class Incinerator : MonoBehaviour
    {
        public Transform Emitter;
        public float Radius = 1.9f;
        public float Height = 3.2f;
        public bool Active;

        private ParticleSystem _flames;
        private Light _light;
        private float _flicker;
        private float _heatAccumulator;

        public void Build()
        {
            Material metal = MaterialFactory.CreateLit(new Color(0.32f, 0.33f, 0.36f), 0.5f, 0.7f);

            GameObject hood = GameObject.CreatePrimitive(PrimitiveType.Cylinder);
            hood.name = "Hood";
            hood.transform.SetParent(transform, false);
            hood.transform.localPosition = new Vector3(0f, Height, 0f);
            hood.transform.localScale = new Vector3(0.9f, 0.35f, 0.9f);
            MeshRenderer renderer = hood.GetComponent<MeshRenderer>();
            if (renderer != null) renderer.material = metal;

            GameObject emitter = new GameObject("Emitter");
            emitter.transform.SetParent(transform, false);
            emitter.transform.localPosition = new Vector3(0f, Height - 0.4f, 0f);
            Emitter = emitter.transform;

            GameObject flameGo = new GameObject("Flames");
            flameGo.transform.SetParent(emitter, false);
            _flames = flameGo.AddComponent<ParticleSystem>();
            ParticleSystem.MainModule main = _flames.main;
            main.startLifetime = 0.7f;
            main.startSpeed = 2.4f;
            main.startSize = 0.55f;
            main.startColor = new Color(1f, 0.55f, 0.12f, 0.85f);
            main.gravity = new Vector3(0f, 1.6f, 0f);
            main.maxParticles = 220;
            main.simulationSpace = ParticleSystemSimulationSpace.World;
            ParticleSystem.EmissionModule emission = _flames.emission;
            emission.rateOverTime = 0f;
            emission.enabled = false;
            ParticleSystemRenderer flameRenderer = _flames.GetComponent<ParticleSystemRenderer>();
            if (flameRenderer != null) flameRenderer.material = MaterialFactory.CreateUnlit(new Color(1f, 0.45f, 0.08f, 0.7f));

            _light = new GameObject("FireLight").AddComponent<Light>();
            _light.transform.SetParent(emitter, false);
            _light.type = LightType.Point;
            _light.range = 9f;
            _light.intensity = 0f;
            _light.color = new Color(1f, 0.55f, 0.2f);
        }

        public void Toggle()
        {
            Active = !Active;
            if (_flames != null)
            {
                ParticleSystem.EmissionModule emission = _flames.emission;
                emission.enabled = Active;
                if (Active) _flames.Play(); else _flames.Stop();
            }
        }

        private void Update()
        {
            _flicker += Time.deltaTime * 9f;
            float flicker = 0.75f + Mathf.Sin(_flicker) * 0.15f + Mathf.Sin(_flicker * 2.7f) * 0.1f;
            if (_light != null) _light.intensity = Active ? 3.4f * flicker : 0f;

            if (!Active) return;

            float dt = Time.deltaTime;
            if (GameManager.Instance == null) return;

            CarlSubject subject = GameManager.Instance.Subject;
            if (subject != null) ApplyBurn(subject, dt);
            for (int i = 0; i < GameManager.Instance.Enemies.Count; i++)
            {
                if (GameManager.Instance.Enemies[i] != null) ApplyBurn(GameManager.Instance.Enemies[i], dt);
            }
        }

        private void ApplyBurn(CarlSubject subject, float dt)
        {
            if (subject == null || subject.Sim.Dead) return;
            if (Emitter == null) return;

            float distance = Vector3.Distance(Emitter.position, subject.transform.position + Vector3.up);
            if (distance > Radius) return;

            _heatAccumulator += dt;
            if (_heatAccumulator < 0.1f) return;
            subject.ApplyBurn(_heatAccumulator * 0.45f);
            _heatAccumulator = 0f;
        }
    }
}
