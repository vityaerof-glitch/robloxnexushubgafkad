using UnityEngine;
using ProjectCarl.Core;

namespace ProjectCarl.Game
{
    /// <summary>
    /// Winch. Hook a limb and pull: the tissue stretches, joints tear and limbs come
    /// off well before the rope snaps.
    /// </summary>
    public class Winch : MonoBehaviour
    {
        public Transform Hook;
        public float RestHeight = 3.8f;
        public CarlSubject Attached;
        public LimbType AttachedLimb;
        public float StretchRatio = 1f;

        private Vector3 _restDistance;

        public void Build()
        {
            Material metal = MaterialFactory.CreateLit(new Color(0.40f, 0.42f, 0.45f), 0.55f, 0.75f);

            CreateBox("Mast", new Vector3(0.3f, 4.2f, 0.3f), new Vector3(0f, 2.1f, 0f), metal);
            CreateBox("Base", new Vector3(1.6f, 0.2f, 1.6f), new Vector3(0f, 0.1f, 0f), metal);

            GameObject hook = new GameObject("Hook");
            hook.transform.SetParent(transform, false);
            hook.transform.localPosition = new Vector3(0f, RestHeight, 0f);
            Hook = hook.transform;
        }

        public void Attach(CarlSubject subject, LimbType limb)
        {
            Attached = subject;
            AttachedLimb = limb;
            StretchRatio = 1f;
            if (subject != null && Hook != null)
            {
                _restDistance = subject.PartOf(limb) != null
                    ? Hook.position - subject.PartOf(limb).position
                    : Vector3.zero;
            }
            if (GameManager.Instance != null) GameManager.Instance.Log("Winch: hooked " + Anatomy.LimbName(limb));
        }

        public void Release()
        {
            Attached = null;
            StretchRatio = 1f;
        }

        private void Update()
        {
            if (Attached == null || Hook == null)
            {
                return;
            }

            Transform part = Attached.PartOf(AttachedLimb);
            if (part == null)
            {
                Release();
                return;
            }

            // Pull the limb upward.
            Rigidbody body = part.GetComponent<Rigidbody>();
            if (body != null && !body.isKinematic)
            {
                body.velocity = Vector3.up * 2.4f;
            }
            else
            {
                part.position += Vector3.up * 1.6f * Time.deltaTime;
            }

            float current = Vector3.Distance(Hook.position, part.position);
            if (_restDistance.magnitude > 0.01f)
            {
                float baseline = _restDistance.magnitude;
                StretchRatio = Mathf.Max(1f, current / Mathf.Max(0.5f, baseline));
                Attached.ApplyStretch(AttachedLimb, StretchRatio);
            }

            if (StretchRatio > 2.4f)
            {
                Release();
                if (GameManager.Instance != null) GameManager.Instance.Log("Winch: rope snapped");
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
