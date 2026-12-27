using UnityEngine;

namespace ProjectCarl.Game
{
    /// <summary>
    /// Small helper that builds materials and throwaway FX without any asset dependency.
    /// Works with the built-in render pipeline and degrades gracefully on URP.
    /// </summary>
    public static class MaterialFactory
    {
        private static Material _blood;
        private static Material _impact;

        private static readonly string[] LitShaders =
        {
            "Universal Render Pipeline/Lit",
            "Standard",
            "Diffuse",
            "Unlit/Color",
            "Sprites/Default"
        };

        private static readonly string[] UnlitShaders =
        {
            "Universal Render Pipeline/Unlit",
            "Unlit/Color",
            "Sprites/Default",
            "Standard"
        };

        public static Material CreateLit(Color color, float smoothness, float metallic)
        {
            Material material = new Material(FindShader(LitShaders));
            SetColor(material, color);
            if (material.HasProperty("_Smoothness")) material.SetFloat("_Smoothness", smoothness);
            if (material.HasProperty("_Glossiness")) material.SetFloat("_Glossiness", smoothness);
            if (material.HasProperty("_Metallic")) material.SetFloat("_Metallic", metallic);
            return material;
        }

        public static Material CreateUnlit(Color color)
        {
            Material material = new Material(FindShader(UnlitShaders));
            SetColor(material, color);
            return material;
        }

        private static Shader FindShader(string[] candidates)
        {
            for (int i = 0; i < candidates.Length; i++)
            {
                Shader shader = Shader.Find(candidates[i]);
                if (shader != null) return shader;
            }
            return Shader.Find("Sprites/Default");
        }

        private static void SetColor(Material material, Color color)
        {
            if (material.HasProperty("_BaseColor")) material.SetColor("_BaseColor", color);
            if (material.HasProperty("_Color")) material.SetColor("_Color", color);
        }

        public static Material Blood
        {
            get
            {
                if (_blood == null) _blood = CreateUnlit(new Color(0.42f, 0.02f, 0.02f, 1f));
                return _blood;
            }
        }

        public static Material Impact
        {
            get
            {
                if (_impact == null) _impact = CreateUnlit(new Color(0.15f, 0.15f, 0.15f, 1f));
                return _impact;
            }
        }

        /// <summary>Flat blood pool that grows with the amount of blood that reached the floor.</summary>
        public static GameObject CreatePool(Vector3 position, float radius)
        {
            GameObject go = GameObject.CreatePrimitive(PrimitiveType.Cylinder);
            go.name = "BloodPool";
            Collider col = go.GetComponent<Collider>();
            if (col != null) Object.Destroy(col);
            go.transform.position = position;
            go.transform.localScale = new Vector3(radius * 2f, 0.01f, radius * 2f);
            go.GetComponent<MeshRenderer>().material = Blood;
            return go;
        }

        public static void SpawnImpact(Vector3 position, Vector3 normal)
        {
            GameObject go = GameObject.CreatePrimitive(PrimitiveType.Quad);
            go.name = "Impact";
            Collider col = go.GetComponent<Collider>();
            if (col != null) Object.Destroy(col);
            go.transform.position = position + normal * 0.01f;
            go.transform.rotation = Quaternion.LookRotation(-normal);
            go.transform.localScale = Vector3.one * 0.12f;
            go.GetComponent<MeshRenderer>().material = Impact;
            Object.Destroy(go, 6f);
        }
    }
}
