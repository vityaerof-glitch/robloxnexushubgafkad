using UnityEngine;

namespace ProjectCarl.Game
{
    /// <summary>
    /// Entry point. Drop this component into an empty scene and press Play:
    /// the lab, the technician, the toolbelt and CARL are generated at runtime.
    /// </summary>
    public class Bootstrap : MonoBehaviour
    {
        private void Start()
        {
            GameManager manager = GameManager.Instance;
            if (manager == null) manager = GetComponent<GameManager>();
            if (manager != null && manager.Lab == null) manager.Build();

            Cursor.lockState = CursorLockMode.Locked;
            Cursor.visible = false;
        }
    }
}
