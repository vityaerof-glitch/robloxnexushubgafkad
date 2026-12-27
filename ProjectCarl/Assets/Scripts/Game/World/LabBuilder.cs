using UnityEngine;

namespace ProjectCarl.Game
{
    /// <summary>
    /// Procedurally builds "The Lab" and the "Vertical Impact Test Site".
    /// Everything is generated from primitives so the project has no asset dependencies.
    /// </summary>
    public class LabBuilder : MonoBehaviour
    {
        public HydraulicPress Press;
        public Incinerator Burner;
        public Guillotine Chopper;
        public Winch Rack;
        public Transform PropRoot;

        private Material _concrete;
        private Material _wall;
        private Material _metal;
        private Material _accent;
        private Material _emissive;

        public void Build()
        {
            _concrete = MaterialFactory.CreateLit(new Color(0.30f, 0.31f, 0.33f), 0.06f, 0f);
            _wall = MaterialFactory.CreateLit(new Color(0.62f, 0.64f, 0.66f), 0.12f, 0.05f);
            _metal = MaterialFactory.CreateLit(new Color(0.45f, 0.47f, 0.50f), 0.55f, 0.75f);
            _accent = MaterialFactory.CreateLit(new Color(0.16f, 0.45f, 0.55f), 0.25f, 0.2f);
            _emissive = MaterialFactory.CreateUnlit(new Color(0.85f, 0.92f, 1f));

            GameObject props = new GameObject("Props");
            props.transform.SetParent(transform, false);
            PropRoot = props.transform;

            BuildShell();
            BuildLighting();
            BuildImpactSite();
            BuildLabProps();
            BuildMachinery();
        }

        private void BuildShell()
        {
            CreateBox("Floor", new Vector3(44f, 0.4f, 44f), new Vector3(0f, -0.2f, 0f), _concrete);
            CreateBox("WallNorth", new Vector3(44f, 6f, 0.5f), new Vector3(0f, 3f, 22f), _wall);
            CreateBox("WallSouth", new Vector3(44f, 6f, 0.5f), new Vector3(0f, 3f, -22f), _wall);
            CreateBox("WallEast", new Vector3(0.5f, 6f, 44f), new Vector3(22f, 3f, 0f), _wall);
            CreateBox("WallWest", new Vector3(0.5f, 6f, 44f), new Vector3(-22f, 3f, 0f), _wall);
            CreateBox("Ceiling", new Vector3(44f, 0.4f, 44f), new Vector3(0f, 6f, 0f), _concrete);

            // Painted safety markings on the floor.
            Material stripe = MaterialFactory.CreateUnlit(new Color(0.85f, 0.72f, 0.1f));
            for (int i = -3; i <= 3; i++)
            {
                CreateBox("Stripe" + i, new Vector3(0.25f, 0.02f, 9f), new Vector3(i * 2.4f, 0.02f, 4f), stripe);
            }
        }

        private void BuildLighting()
        {
            for (int x = -1; x <= 1; x += 2)
            {
                for (int z = -1; z <= 1; z += 2)
                {
                    Vector3 position = new Vector3(x * 8.5f, 5.5f, z * 8.5f);
                    GameObject lamp = CreateBox("Lamp", new Vector3(3.2f, 0.12f, 1.1f), position, _emissive);
                    Light light = new GameObject("Light").AddComponent<Light>();
                    light.transform.position = position - Vector3.up * 0.2f;
                    light.type = LightType.Point;
                    light.range = 16f;
                    light.intensity = 1.9f;
                    light.color = new Color(0.94f, 0.96f, 1f);
                    light.shadows = LightShadows.Soft;
                    light.transform.SetParent(transform, false);
                }
            }
        }

        private void BuildImpactSite()
        {
            // Raised platform (16 studs in the reference project is roughly 4.5 m).
            CreateBox("ImpactPlatform", new Vector3(12f, 0.4f, 12f), new Vector3(-14f, 3.8f, 0f), _concrete);
            CreateBox("PlatformEdge", new Vector3(12f, 0.9f, 0.2f), new Vector3(-14f, 4.45f, -6.1f), _accent);

            // Ramp: 4.0 m rise over an 11.8 m run.
            float angle = Mathf.Atan2(4f, 11.8f) * Mathf.Rad2Deg;
            GameObject ramp = CreateBox("ImpactRamp", new Vector3(3.2f, 0.3f, 12.45f), new Vector3(-14f, 2f, -11.9f), _metal);
            ramp.transform.rotation = Quaternion.Euler(-angle, 0f, 0f);

            // Safety railings.
            CreateBox("RailA", new Vector3(12f, 0.12f, 0.12f), new Vector3(-14f, 5.4f, 6f), _accent);
            CreateBox("RailB", new Vector3(0.12f, 0.12f, 12f), new Vector3(-20f, 5.4f, 0f), _accent);
            CreateBox("RailC", new Vector3(0.12f, 0.12f, 12f), new Vector3(-8f, 5.4f, 0f), _accent);
            for (int i = -2; i <= 2; i++)
            {
                CreateBox("RailPost" + i, new Vector3(0.12f, 1.2f, 0.12f), new Vector3(-14f + i * 2.8f, 5f, 6f), _accent);
            }
        }

        private void BuildLabProps()
        {
            // Crates.
            Vector3[] crateSpots =
            {
                new Vector3(6.5f, 0.5f, -3f), new Vector3(7.6f, 0.5f, -3.6f), new Vector3(6.8f, 1.5f, -3.2f),
                new Vector3(-6.5f, 0.5f, 5f), new Vector3(-7.6f, 0.5f, 4.4f)
            };
            for (int i = 0; i < crateSpots.Length; i++)
            {
                CreateBox("Crate" + i, new Vector3(1f, 1f, 1f), crateSpots[i], _metal);
            }

            // Barrels.
            for (int i = 0; i < 4; i++)
            {
                CreateCylinder("Barrel" + i, new Vector3(0.6f, 0.45f, 0.6f), new Vector3(3f + i * 0.9f, 0.45f, -8f), _accent);
            }

            // Operating table in the middle of the lab.
            CreateBox("TableTop", new Vector3(1.1f, 0.12f, 2.4f), new Vector3(0f, 0.9f, 2.5f), _wall);
            CreateBox("TableLegA", new Vector3(0.12f, 0.9f, 0.12f), new Vector3(-0.45f, 0.45f, 1.5f), _metal);
            CreateBox("TableLegB", new Vector3(0.12f, 0.9f, 0.12f), new Vector3(0.45f, 0.45f, 1.5f), _metal);
            CreateBox("TableLegC", new Vector3(0.12f, 0.9f, 0.12f), new Vector3(-0.45f, 0.45f, 3.5f), _metal);
            CreateBox("TableLegD", new Vector3(0.12f, 0.9f, 0.12f), new Vector3(0.45f, 0.45f, 3.5f), _metal);

            // Monitoring station.
            CreateBox("Desk", new Vector3(2.2f, 0.1f, 0.9f), new Vector3(-9f, 0.95f, -6f), _wall);
            for (int i = 0; i < 3; i++)
            {
                CreateBox("Monitor" + i, new Vector3(0.7f, 0.45f, 0.06f), new Vector3(-9.7f + i * 0.8f, 1.25f, -6f), _emissive);
            }

            // IV stands and medical carts.
            for (int i = 0; i < 3; i++)
            {
                Vector3 spot = new Vector3(-3.5f + i * 3.2f, 0f, 8.5f);
                CreateCylinder("IVStand" + i, new Vector3(0.08f, 0.55f, 0.08f), spot + new Vector3(0f, 1.1f, 0f), _metal);
                CreateBox("IVBag" + i, new Vector3(0.18f, 0.28f, 0.08f), spot + new Vector3(0.2f, 1.75f, 0f), _accent);
            }

            // Target boards used for ballistic tests.
            for (int i = 0; i < 3; i++)
            {
                CreateBox("Target" + i, new Vector3(1.1f, 1.1f, 0.12f), new Vector3(4f + i * 1.5f, 1.6f, 18f), _accent);
            }
        }

        private void BuildMachinery()
        {
            // Hydraulic press.
            GameObject pressGo = new GameObject("HydraulicPress");
            pressGo.transform.SetParent(transform, false);
            pressGo.transform.position = new Vector3(12f, 0f, 4f);
            Press = pressGo.AddComponent<HydraulicPress>();
            Press.Build();

            // Incinerator.
            GameObject burnerGo = new GameObject("Incinerator");
            burnerGo.transform.SetParent(transform, false);
            burnerGo.transform.position = new Vector3(-8f, 0f, 12f);
            Burner = burnerGo.AddComponent<Incinerator>();
            Burner.Build();

            // Guillotine.
            GameObject chopperGo = new GameObject("Guillotine");
            chopperGo.transform.SetParent(transform, false);
            chopperGo.transform.position = new Vector3(4f, 0f, 12f);
            Chopper = chopperGo.AddComponent<Guillotine>();
            Chopper.Build();

            // Winch / rack.
            GameObject winchGo = new GameObject("Winch");
            winchGo.transform.SetParent(transform, false);
            winchGo.transform.position = new Vector3(-2f, 0f, 15f);
            Rack = winchGo.AddComponent<Winch>();
            Rack.Build();
        }

        public GameObject CreateBox(string name, Vector3 size, Vector3 position, Material material)
        {
            GameObject go = GameObject.CreatePrimitive(PrimitiveType.Cube);
            go.name = name;
            go.transform.position = position;
            go.transform.localScale = size;
            MeshRenderer renderer = go.GetComponent<MeshRenderer>();
            if (renderer != null && material != null) renderer.material = material;
            go.transform.SetParent(transform, false);
            return go;
        }

        public GameObject CreateCylinder(string name, Vector3 size, Vector3 position, Material material)
        {
            GameObject go = GameObject.CreatePrimitive(PrimitiveType.Cylinder);
            go.name = name;
            go.transform.position = position;
            go.transform.localScale = size;
            MeshRenderer renderer = go.GetComponent<MeshRenderer>();
            if (renderer != null && material != null) renderer.material = material;
            go.transform.SetParent(transform, false);
            return go;
        }
    }
}
