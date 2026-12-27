using UnityEngine;
using ProjectCarl.Core;

namespace ProjectCarl.Game
{
    /// <summary>
    /// Thin particle helpers for blood. One shared particle system emits the spray,
    /// the pools are flat cylinders that grow while the subject keeps bleeding.
    /// </summary>
    public static class BloodFx
    {
        private static ParticleSystem _spray;
        private static Transform _poolRoot;
        private static int _poolCount;

        public static void Ensure(Transform parent)
        {
            if (_spray == null)
            {
                GameObject go = new GameObject("BloodSpray");
                if (parent != null) go.transform.SetParent(parent, false);
                _spray = go.AddComponent<ParticleSystem>();
                ParticleSystem.MainModule main = _spray.main;
                main.startLifetime = 1.6f;
                main.startSpeed = 7f;
                main.startSize = 0.085f;
                main.startColor = new Color(0.45f, 0.02f, 0.02f, 1f);
                main.gravity = new Vector3(0f, -16f, 0f);
                main.maxParticles = 900;
                main.simulationSpace = ParticleSystemSimulationSpace.World;
                main.playOnAwake = false;

                ParticleSystem.EmissionModule emission = _spray.emission;
                emission.enabled = false;

                ParticleSystemRenderer renderer = _spray.GetComponent<ParticleSystemRenderer>();
                if (renderer != null) renderer.material = MaterialFactory.Blood;
                _spray.Play();
            }

            if (_poolRoot == null)
            {
                GameObject root = new GameObject("BloodPools");
                if (parent != null) root.transform.SetParent(parent, false);
                _poolRoot = root.transform;
            }
        }

        public static void Spray(Vector3 position, Vector3 direction, float amount)
        {
            Ensure(null);
            if (_spray == null) return;

            int count = Mathf.Clamp(Mathf.RoundToInt(amount * 0.6f), 3, 40);
            float speed = Mathf.Clamp(amount * 0.12f, 2.5f, 11f);

            ParticleSystem.EmitParams emit = new ParticleSystem.EmitParams();
            emit.position = position;
            emit.velocity = direction.normalized * speed + new Vector3(
                Random.Range(-0.6f, 0.6f), Random.Range(0f, 1.4f), Random.Range(-0.6f, 0.6f));
            emit.startLifetime = Random.Range(0.7f, 1.7f);
            emit.startSize = Random.Range(0.05f, 0.13f);
            emit.startColor = new Color(0.45f, 0.02f, 0.02f, 1f);
            _spray.Emit(emit, count);
        }

        public static void Pool(Vector3 position, float amount)
        {
            Ensure(null);
            if (_poolRoot == null) return;
            if (_poolCount > 140) return;

            GameObject pool = MaterialFactory.CreatePool(position, Mathf.Clamp(amount * 0.02f, 0.12f, 0.9f));
            pool.transform.SetParent(_poolRoot, false);
            _poolCount++;
        }

        public static void ClearPools()
        {
            _poolCount = 0;
            if (_poolRoot == null) return;
            for (int i = _poolRoot.childCount - 1; i >= 0; i--)
            {
                Object.Destroy(_poolRoot.GetChild(i).gameObject);
            }
        }

        /// <summary>Attach a visible wound marker to a body part.</summary>
        public static void Wound(Transform part, Vector3 localPoint, float severity)
        {
            if (part == null) return;
            GameObject go = GameObject.CreatePrimitive(PrimitiveType.Sphere);
            go.name = "Wound";
            Collider col = go.GetComponent<Collider>();
            if (col != null) Object.Destroy(col);
            go.transform.SetParent(part, false);
            go.transform.localPosition = localPoint;
            float size = Mathf.Clamp(0.05f + severity * 0.12f, 0.05f, 0.22f);
            go.transform.localScale = Vector3.one * size;
            go.GetComponent<MeshRenderer>().material = MaterialFactory.Blood;
        }
    }
}
