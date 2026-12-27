#if UNITY_EDITOR
using System.IO;
using UnityEditor;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.SceneManagement;
using ProjectCarl.Game;

namespace ProjectCarl.EditorTools
{
    /// <summary>
    /// Creates a ready to play scene. Everything else is generated at runtime,
    /// so the scene file stays tiny and reviewable.
    ///
    /// Menu:    Project Carl > Build Playable Scene
    /// CLI:     Unity -batchmode -quit -projectPath . \
    ///              -executeMethod ProjectCarl.EditorTools.ProjectCarlSceneBuilder.BuildFromCommandLine
    /// </summary>
    public static class ProjectCarlSceneBuilder
    {
        [MenuItem("Project Carl/Build Playable Scene")]
        public static void BuildScene()
        {
            Scene scene = EditorSceneManager.NewScene(NewSceneSetup.EmptyScene, NewSceneMode.Single);

            GameObject lightGo = new GameObject("Directional Light");
            Light light = lightGo.AddComponent<Light>();
            light.type = LightType.Directional;
            light.intensity = 0.65f;
            light.color = new Color(0.92f, 0.95f, 1f);
            lightGo.transform.rotation = Quaternion.Euler(48f, 32f, 0f);

            GameObject root = new GameObject("ProjectCarl");
            root.AddComponent<GameManager>();
            root.AddComponent<Bootstrap>();

            string folder = Path.Combine(Application.dataPath, "Scenes");
            if (!Directory.Exists(folder)) Directory.CreateDirectory(folder);
            string path = "Assets/Scenes/ProjectCarl.unity";
            EditorSceneManager.SaveScene(scene, path);
            AssetDatabase.Refresh();

            Debug.Log("[ProjectCarl] Playable scene written to " + path);
        }

        public static void BuildFromCommandLine()
        {
            BuildScene();
        }
    }
}
#endif
