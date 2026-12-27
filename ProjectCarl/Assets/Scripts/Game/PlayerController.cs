using UnityEngine;

namespace ProjectCarl.Game
{
    /// <summary>
    /// First person controller built on CharacterController.
    /// Legacy input is used on purpose so the project runs without the Input System package.
    /// </summary>
    [RequireComponent(typeof(CharacterController))]
    public class PlayerController : MonoBehaviour
    {
        public float WalkSpeed = 4.6f;
        public float SprintSpeed = 7.4f;
        public float CrouchSpeed = 2.1f;
        public float JumpHeight = 1.1f;
        public float Gravity = 24f;
        public float MouseSensitivity = 0.12f;

        /// <summary>Extra pitch applied by weapon recoil, decayed by the interactor.</summary>
        public float RecoilOffset;

        public Camera Eye;
        public Transform Head;
        public PlayerInteractor Interactor;

        private CharacterController _controller;
        private Vector3 _velocity;
        private float _bobTimer;
        private float _pitch;
        private bool _crouching;

        private void Awake()
        {
            _controller = GetComponent<CharacterController>();
        }

        public void Build(Camera camera, PlayerInteractor interactor)
        {
            Eye = camera;
            Interactor = interactor;
            Head = camera.transform;
        }

        private void Update()
        {
            HandleLook();
            HandleMove();

            if (Input.GetKeyDown(KeyCode.Escape))
            {
                Cursor.lockState = Cursor.lockState == CursorLockMode.Locked
                    ? CursorLockMode.None
                    : CursorLockMode.Locked;
            }
        }

        private void HandleLook()
        {
            float mx = Input.GetAxisRaw("Mouse X") * MouseSensitivity;
            float my = Input.GetAxisRaw("Mouse Y") * MouseSensitivity;
            if (Cursor.lockState != CursorLockMode.Locked) return;

            transform.Rotate(Vector3.up, mx, Space.World);
            _pitch = Mathf.Clamp(_pitch - my, -85f, 85f);
            if (Head != null) Head.localRotation = Quaternion.Euler(_pitch - RecoilOffset, 0f, 0f);
        }

        private void HandleMove()
        {
            float x = Input.GetAxisRaw("Horizontal");
            float z = Input.GetAxisRaw("Vertical");
            Vector3 input = new Vector3(x, 0f, z);
            if (input.sqrMagnitude > 1f) input.Normalize();

            bool sprint = Input.GetKey(KeyCode.LeftShift) && !_crouching;
            _crouching = Input.GetKey(KeyCode.LeftControl);
            float speed = _crouching ? CrouchSpeed : (sprint ? SprintSpeed : WalkSpeed);

            Vector3 horizontal = transform.TransformDirection(input) * speed;

            if (_controller.isGrounded)
            {
                if (_velocity.y < 0f) _velocity.y = -2f;
                if (Input.GetButtonDown("Jump"))
                {
                    _velocity.y = Mathf.Sqrt(JumpHeight * 2f * Gravity);
                }
            }
            else
            {
                _velocity.y -= Gravity * Time.deltaTime;
            }

            Vector3 motion = horizontal + Vector3.up * _velocity.y;
            _controller.Move(motion * Time.deltaTime);

            // Subtle head bob while running.
            if (input.sqrMagnitude > 0.01f && _controller.isGrounded)
            {
                _bobTimer += Time.deltaTime * (sprint ? 12f : 8f);
                if (Head != null)
                {
                    float bob = Mathf.Sin(_bobTimer) * (sprint ? 0.035f : 0.018f);
                    Head.localPosition = new Vector3(0f, 1.62f + bob, 0f);
                }
            }
            else if (Head != null)
            {
                Head.localPosition = Vector3.Lerp(Head.localPosition, new Vector3(0f, 1.62f, 0f), Time.deltaTime * 8f);
            }
        }

        public Vector3 EyePosition
        {
            get { return Head != null ? Head.position : transform.position + Vector3.up * 1.62f; }
        }

        public Vector3 EyeForward
        {
            get { return Head != null ? Head.forward : transform.forward; }
        }
    }
}
