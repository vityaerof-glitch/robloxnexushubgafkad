using UnityEngine;

namespace ProjectCarl.Game
{
    /// <summary>Deploys physics props into the lab for impact tests.</summary>
    public class PropSpawner : MonoBehaviour
    {
        public Transform Root;

        private static readonly string[] Kinds = { "crate", "barrel", "block", "sphere", "plank" };

        public GameObject SpawnRandom(Vector3 position)
        {
            string kind = Kinds[Random.Range(0, Kinds.Length)];
            return Spawn(kind, position);
        }

        public GameObject Spawn(string kind, Vector3 position)
        {
            PrimitiveType type = PrimitiveType.Cube;
            Vector3 size = Vector3.one;

            switch (kind)
            {
                case "barrel":
                    type = PrimitiveType.Cylinder;
                    size = new Vector3(0.62f, 0.45f, 0.62f);
                    break;
                case "sphere":
                    type = PrimitiveType.Sphere;
                    size = Vector3.one * 0.6f;
                    break;
                case "plank":
                    size = new Vector3(0.25f, 0.12f, 2.4f);
                    break;
                case "block":
                    size = Vector3.one * 0.8f;
                    break;
                default:
                    size = Vector3.one;
                    break;
            }

            GameObject go = GameObject.CreatePrimitive(type);
            go.name = "Prop_" + kind;
            go.transform.position = position + Vector3.up * (size.y + 0.05f);
            go.transform.localScale = size;
            go.transform.rotation = Random.rotation;

            Material material = MaterialFactory.CreateLit(new Color(
                Random.Range(0.25f, 0.75f), Random.Range(0.25f, 0.7f), Random.Range(0.25f, 0.7f)), 0.2f, 0.1f);
            MeshRenderer renderer = go.GetComponent<MeshRenderer>();
            if (renderer != null) renderer.material = material;

            Rigidbody body = go.AddComponent<Rigidbody>();
            body.mass = Mathf.Max(0.5f, size.x * size.y * size.z * 220f);

            if (Root != null) go.transform.SetParent(Root, true);
            return go;
        }
    }
}
