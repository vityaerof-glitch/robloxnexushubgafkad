using UnityEngine;
using ProjectCarl.Core;

namespace ProjectCarl.Game
{
    /// <summary>
    /// Hydraulic press. Drop the plate onto whatever is underneath and the tissue
    /// underneath is crushed: bone first, then everything the bone was protecting.
    /// </summary>
    public class HydraulicPress : MonoBehaviour
    {
        public Transform Plate;
        public float RestHeight = 3.4f;
        public float BottomHeight = 0.45f;
        public float Speed = 1.15f;
        public bool Running;

        private float _height;
        private int _state; // 0 idle, 1 descending, 2 rising

        public void Build()
        {
            Material frame = MaterialFactory.CreateLit(new Color(0.35f, 0.37f, 0.40f), 0.5f, 0.7f);
            Material plate = MaterialFactory.CreateLit(new Color(0.55f, 0.56f, 0.58f), 0.65f, 0.85f);

            CreateBox("PostA", new Vector3(0.35f, 4.2f, 0.35f), new Vector3(-1.1f, 2.1f, 0f), frame);
            CreateBox("PostB", new Vector3(0.35f, 4.2f, 0.35f), new Vector3(1.1f, 2.1f, 0f), frame);
            CreateBox("Beam", new Vector3(2.8f, 0.4f, 0.6f), new Vector3(0f, 4.1f, 0f), frame);

            GameObject plateGo = CreateBox("Plate", new Vector3(2.2f, 0.35f, 2.2f), new Vector3(0f, RestHeight, 0f), plate);
            Plate = plateGo.transform;

            _height = RestHeight;
        }

        public void Trigger()
        {
            if (_state == 0) _state = 1;
        }

        private void Update()
        {
            if (_state == 1)
            {
                _height = Mathf.MoveTowards(_height, BottomHeight, Speed * Time.deltaTime);
                ApplyHeight();
                CrushUnderPlate();
                if (_height <= BottomHeight + 0.001f) _state = 2;
            }
            else if (_state == 2)
            {
                _height = Mathf.MoveTowards(_height, RestHeight, Speed * 0.7f * Time.deltaTime);
                ApplyHeight();
                if (_height >= RestHeight - 0.001f) _state = 0;
            }
            Running = _state != 0;
        }

        private void ApplyHeight()
        {
            if (Plate != null) Plate.localPosition = new Vector3(0f, _height, 0f);
        }

        private void CrushUnderPlate()
        {
            if (Plate == null) return;
            Vector3 origin = Plate.position + Vector3.up * 0.1f;
            RaycastHit hit;
            if (!Physics.Raycast(origin, Vector3.down, out hit, 6f)) return;

            CarlSubject subject = hit.collider.GetComponentInParent<CarlSubject>();
            if (subject == null) return;

            subject.CrushPoint = hit.point;
            HitResult result = subject.ApplyCrush(55f);
            if (GameManager.Instance != null && result.Hit)
            {
                GameManager.Instance.Log("Press crushed " + Anatomy.LimbName(result.Limb));
            }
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
