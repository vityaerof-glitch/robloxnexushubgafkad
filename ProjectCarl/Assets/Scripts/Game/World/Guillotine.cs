using UnityEngine;
using ProjectCarl.Core;

namespace ProjectCarl.Game
{
    /// <summary>
    /// Guillotine. A heavy blade drops on command; if a neck is under it the neck is
    /// gone and the head stays on the floor next to the body.
    /// </summary>
    public class Guillotine : MonoBehaviour
    {
        public Transform Blade;
        public float RestHeight = 2.9f;
        public float CutHeight = 0.75f;
        public bool Running;

        private float _height;
        private float _holdTimer;
        private int _state; // 0 idle, 1 dropping, 2 hold, 3 rising

        public void Build()
        {
            Material frame = MaterialFactory.CreateLit(new Color(0.30f, 0.31f, 0.34f), 0.45f, 0.7f);
            Material blade = MaterialFactory.CreateLit(new Color(0.72f, 0.74f, 0.78f), 0.8f, 0.9f);

            CreateBox("PostA", new Vector3(0.28f, 3.2f, 0.28f), new Vector3(-0.85f, 1.6f, 0f), frame);
            CreateBox("PostB", new Vector3(0.28f, 3.2f, 0.28f), new Vector3(0.85f, 1.6f, 0f), frame);
            CreateBox("TopBeam", new Vector3(2.2f, 0.3f, 0.4f), new Vector3(0f, 3.1f, 0f), frame);

            GameObject bladeGo = CreateBox("Blade", new Vector3(1.8f, 1.5f, 0.12f), new Vector3(0f, RestHeight, 0f), blade);
            Blade = bladeGo.transform;

            _height = RestHeight;
        }

        public void Trigger()
        {
            if (_state == 0) _state = 1;
        }

        private void Update()
        {
            float dt = Time.deltaTime;

            if (_state == 1)
            {
                _height = Mathf.MoveTowards(_height, CutHeight, 9f * dt);
                ApplyHeight();
                TrySever();
                if (_height <= CutHeight + 0.001f)
                {
                    _state = 2;
                    _holdTimer = 2.5f;
                }
            }
            else if (_state == 2)
            {
                _holdTimer -= dt;
                if (_holdTimer <= 0f) _state = 3;
            }
            else if (_state == 3)
            {
                _height = Mathf.MoveTowards(_height, RestHeight, 3.2f * dt);
                ApplyHeight();
                if (_height >= RestHeight - 0.001f) _state = 0;
            }
            Running = _state != 0;
        }

        private void ApplyHeight()
        {
            if (Blade != null) Blade.localPosition = new Vector3(0f, _height, 0f);
        }

        private void TrySever()
        {
            if (Blade == null) return;
            if (GameManager.Instance == null || GameManager.Instance.Subject == null) return;

            CarlSubject subject = GameManager.Instance.Subject;
            Transform head = subject.PartOf(LimbType.Head);
            Transform neck = subject.PartOf(LimbType.Neck);
            if (neck == null) return;

            float bladeY = Blade.position.y;
            float neckY = neck.position.y;
            float dx = neck.position.x - Blade.position.x;
            float dz = neck.position.z - Blade.position.z;
            if (dx * dx + dz * dz > 0.9f) return;
            if (neckY > bladeY + 0.4f) return;

            subject.Sim.Damage.Sever(LimbType.Neck, "guillotine");
            subject.CutLimb(LimbType.Neck);
            if (head != null)
            {
                subject.Sim.Damage.Sever(LimbType.Head, "guillotine");
                subject.CutLimb(LimbType.Head);
            }
            GameManager.Instance.Log("Guillotine: cervical severance");
        }

        private GameObject CreateBox(string name, Vector3 size, Vector3 localPosition, Material material)
        {
            GameObject go = GameObject.CreatePrimitive(PrimitiveType.Cube);
            go.name = name;
            go.transform.SetParent(transform, false);
            go.transform.localPosition = localPosition;
            go.transform.localScale = size;
            MeshRenderer renderer = go.GetComponent<MeshRenderer>();
            if (renderer != null) renderer.material = material;
            return go;
        }
    }
}
