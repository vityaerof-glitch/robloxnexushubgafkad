using UnityEngine;
using ProjectCarl.Core;

namespace ProjectCarl.Game
{
    /// <summary>
    /// Grabs, holds, freezes and throws rigid bodies. Used to lift CARL off the floor,
    /// hang him from the winch or fling him into the press.
    /// </summary>
    public class PhysicsGun : WeaponBase
    {
        public Transform HoldPoint;
        public float HoldDistance = 3.2f;
        public float ThrowPower = 26f;

        private Rigidbody _held;
        private bool _frozen;

        public bool HoldingSomething
        {
            get { return _held != null; }
        }

        public void Build(WeaponProfile profile, Transform holdPoint)
        {
            Profile = profile;
            HoldPoint = holdPoint;
        }

        public override bool Fire(PlayerInteractor owner)
        {
            if (!base.Fire(owner)) return false;

            Camera cam = owner.Eye;
            if (cam == null) return false;

            RaycastHit hit;
            if (Physics.Raycast(cam.transform.position, cam.transform.forward, out hit, 60f))
            {
                Rigidbody body = hit.rigidbody;
                if (body != null)
                {
                    body.isKinematic = false;
                    body.WakeUp();
                    body.AddForce((cam.transform.forward + Vector3.up * 0.15f) * ThrowPower, ForceMode.Impulse);
                    if (owner.Manager != null) owner.Manager.Log("Physics manipulator: impulse applied");
                }
                else
                {
                    MaterialFactory.SpawnImpact(hit.point, hit.normal);
                }
            }
            return true;
        }

        public void AltFire(PlayerInteractor owner)
        {
            if (_held != null)
            {
                Release(owner, false);
                return;
            }

            Camera cam = owner.Eye;
            if (cam == null) return;

            RaycastHit hit;
            if (!Physics.Raycast(cam.transform.position, cam.transform.forward, out hit, 40f)) return;
            Rigidbody body = hit.rigidbody;
            if (body == null) return;

            _held = body;
            _frozen = false;
            if (owner.Manager != null) owner.Manager.Log("Physics manipulator: object grabbed");
        }

        public void Release(PlayerInteractor owner, bool throwIt)
        {
            if (_held == null) return;
            Rigidbody body = _held;
            _held = null;

            body.isKinematic = false;
            body.WakeUp();

            if (throwIt && owner.Eye != null)
            {
                body.AddForce(owner.Eye.transform.forward * ThrowPower * 1.4f, ForceMode.Impulse);
            }
            else if (_frozen)
            {
                body.isKinematic = true;
            }
            _frozen = false;
        }

        public override void Tick(float dt)
        {
            base.Tick(dt);
            if (_held == null || HoldPoint == null) return;

            Vector3 target = HoldPoint.position;
            Vector3 delta = target - _held.position;
            _held.velocity = delta * 9f;

            if (delta.magnitude < 0.6f)
            {
                _held.velocity = Vector3.zero;
                _held.angularVelocity = Vector3.zero;
            }
        }
    }
}
