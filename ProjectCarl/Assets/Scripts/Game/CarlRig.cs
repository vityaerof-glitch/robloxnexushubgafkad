using System.Collections.Generic;
using UnityEngine;
using ProjectCarl.Core;

namespace ProjectCarl.Game
{
    /// <summary>
    /// Builds the CARL mannequin out of primitives (no external model needed) and
    /// wires the parts together with ball joints so it can be switched between a
    /// controlled standing pose and a full ragdoll.
    /// </summary>
    public class CarlRig : MonoBehaviour
    {
        public Transform Container;

        private readonly Dictionary<LimbType, Transform> _parts = new Dictionary<LimbType, Transform>();
        private readonly Dictionary<LimbType, Rigidbody> _bodies = new Dictionary<LimbType, Rigidbody>();
        private readonly Dictionary<LimbType, ConfigurableJoint> _joints = new Dictionary<LimbType, ConfigurableJoint>();
        private readonly Dictionary<LimbType, LimbType> _parents = new Dictionary<LimbType, LimbType>();
        private readonly Dictionary<LimbType, Vector3> _basePosition = new Dictionary<LimbType, Vector3>();
        private readonly Dictionary<LimbType, Vector3> _anchorLocal = new Dictionary<LimbType, Vector3>();

        private bool _ragdoll;

        public bool IsRagdoll
        {
            get { return _ragdoll; }
        }

        public Transform Part(LimbType limb)
        {
            Transform part;
            return _parts.TryGetValue(limb, out part) ? part : null;
        }

        public Rigidbody Body(LimbType limb)
        {
            Rigidbody body;
            return _bodies.TryGetValue(limb, out body) ? body : null;
        }

        public IEnumerable<Transform> AllParts
        {
            get { return _parts.Values; }
        }

        public void Build(Transform parent, Material skin)
        {
            GameObject containerGo = new GameObject("CarlParts");
            containerGo.transform.SetParent(parent, false);
            Container = containerGo.transform;

            // Head
            AddPart(LimbType.Head, PrimitiveType.Sphere, new Vector3(0.30f, 0.30f, 0.32f),
                new Vector3(0f, 2.13f, 0f), LimbType.Torso, new Vector3(0f, -0.16f, 0f), skin, false);
            AddPart(LimbType.Neck, PrimitiveType.Cube, new Vector3(0.15f, 0.12f, 0.15f),
                new Vector3(0f, 1.94f, 0f), LimbType.Torso, new Vector3(0f, -0.05f, 0f), skin, false);
            AddPart(LimbType.Torso, PrimitiveType.Cube, new Vector3(0.52f, 0.36f, 0.28f),
                new Vector3(0f, 1.70f, 0f), LimbType.Pelvis, new Vector3(0f, -0.19f, 0f), skin, false);
            AddPart(LimbType.Stomach, PrimitiveType.Cube, new Vector3(0.46f, 0.30f, 0.26f),
                new Vector3(0f, 1.37f, 0f), LimbType.Torso, new Vector3(0f, 0.16f, 0f), skin, false);
            AddPart(LimbType.Pelvis, PrimitiveType.Cube, new Vector3(0.44f, 0.26f, 0.28f),
                new Vector3(0f, 1.09f, 0f), LimbType.None, Vector3.zero, skin, false);

            // Arms
            AddPart(LimbType.LeftUpperArm, PrimitiveType.Cylinder, new Vector3(0.13f, 0.17f, 0.13f),
                new Vector3(-0.33f, 1.55f, 0f), LimbType.Torso, new Vector3(0f, 0.17f, 0f), skin, false);
            AddPart(LimbType.LeftLowerArm, PrimitiveType.Cylinder, new Vector3(0.12f, 0.16f, 0.12f),
                new Vector3(-0.35f, 1.22f, 0f), LimbType.LeftUpperArm, new Vector3(0f, 0.16f, 0f), skin, false);
            AddPart(LimbType.LeftHand, PrimitiveType.Cube, new Vector3(0.11f, 0.14f, 0.08f),
                new Vector3(-0.36f, 0.99f, 0f), LimbType.LeftLowerArm, new Vector3(0f, 0.07f, 0f), skin, true);
            AddPart(LimbType.RightUpperArm, PrimitiveType.Cylinder, new Vector3(0.13f, 0.17f, 0.13f),
                new Vector3(0.33f, 1.55f, 0f), LimbType.Torso, new Vector3(0f, 0.17f, 0f), skin, false);
            AddPart(LimbType.RightLowerArm, PrimitiveType.Cylinder, new Vector3(0.12f, 0.16f, 0.12f),
                new Vector3(0.35f, 1.22f, 0f), LimbType.RightUpperArm, new Vector3(0f, 0.16f, 0f), skin, false);
            AddPart(LimbType.RightHand, PrimitiveType.Cube, new Vector3(0.11f, 0.14f, 0.08f),
                new Vector3(0.36f, 0.99f, 0f), LimbType.RightLowerArm, new Vector3(0f, 0.07f, 0f), skin, true);

            // Legs
            AddPart(LimbType.LeftUpperLeg, PrimitiveType.Cylinder, new Vector3(0.17f, 0.225f, 0.17f),
                new Vector3(-0.13f, 0.735f, 0f), LimbType.Pelvis, new Vector3(0f, 0.225f, 0f), skin, false);
            AddPart(LimbType.LeftLowerLeg, PrimitiveType.Cylinder, new Vector3(0.15f, 0.20f, 0.15f),
                new Vector3(-0.13f, 0.30f, 0f), LimbType.LeftUpperLeg, new Vector3(0f, 0.20f, 0f), skin, false);
            AddPart(LimbType.LeftFoot, PrimitiveType.Cube, new Vector3(0.14f, 0.09f, 0.28f),
                new Vector3(-0.13f, 0.045f, 0.06f), LimbType.LeftLowerLeg, new Vector3(0f, 0.20f, 0f), skin, true);
            AddPart(LimbType.RightUpperLeg, PrimitiveType.Cylinder, new Vector3(0.17f, 0.225f, 0.17f),
                new Vector3(0.13f, 0.735f, 0f), LimbType.Pelvis, new Vector3(0f, 0.225f, 0f), skin, false);
            AddPart(LimbType.RightLowerLeg, PrimitiveType.Cylinder, new Vector3(0.15f, 0.20f, 0.15f),
                new Vector3(0.13f, 0.30f, 0f), LimbType.RightUpperLeg, new Vector3(0f, 0.20f, 0f), skin, false);
            AddPart(LimbType.RightFoot, PrimitiveType.Cube, new Vector3(0.14f, 0.09f, 0.28f),
                new Vector3(0.13f, 0.045f, 0.06f), LimbType.RightLowerLeg, new Vector3(0f, 0.20f, 0f), skin, true);

            // Joints are created after every part exists.
            foreach (KeyValuePair<LimbType, LimbType> pair in _parents)
            {
                if (pair.Value == LimbType.None) continue;
                Connect(pair.Key, pair.Value);
            }

            ApplyStandingPose(0f);
        }

        private void AddPart(LimbType limb, PrimitiveType type, Vector3 scale, Vector3 localPosition,
            LimbType parent, Vector3 anchorLocal, Material skin, bool lockedAngular)
        {
            GameObject go = GameObject.CreatePrimitive(type);
            go.name = "Carl_" + limb.ToString();
            go.transform.SetParent(Container, false);
            go.transform.localPosition = localPosition;
            go.transform.localRotation = Quaternion.identity;
            go.transform.localScale = scale;

            MeshRenderer renderer = go.GetComponent<MeshRenderer>();
            if (renderer != null) renderer.material = skin;

            Rigidbody body = go.AddComponent<Rigidbody>();
            body.mass = EstimateMass(limb);
            body.isKinematic = true;
            body.useGravity = true;
            body.interpolation = RigidbodyInterpolation.Interpolate;
            body.collisionDetectionMode = CollisionDetectionMode.Discrete;

            _parts[limb] = go.transform;
            _bodies[limb] = body;
            _basePosition[limb] = localPosition;
            _anchorLocal[limb] = anchorLocal;
            if (parent != LimbType.None) _parents[limb] = parent;
            _lockedAngular[limb] = lockedAngular;
        }

        private readonly Dictionary<LimbType, bool> _lockedAngular = new Dictionary<LimbType, bool>();

        private static float EstimateMass(LimbType limb)
        {
            switch (limb)
            {
                case LimbType.Torso: return 24f;
                case LimbType.Stomach: return 14f;
                case LimbType.Pelvis: return 16f;
                case LimbType.Head: return 5f;
                case LimbType.Neck: return 2f;
                case LimbType.LeftUpperLeg:
                case LimbType.RightUpperLeg: return 9f;
                case LimbType.LeftLowerLeg:
                case LimbType.RightLowerLeg: return 5f;
                case LimbType.LeftUpperArm:
                case LimbType.RightUpperArm: return 3f;
                default: return 2f;
            }
        }

        private void Connect(LimbType child, LimbType parent)
        {
            Rigidbody childBody;
            Rigidbody parentBody;
            if (!_bodies.TryGetValue(child, out childBody)) return;
            if (!_bodies.TryGetValue(parent, out parentBody)) return;

            ConfigurableJoint joint = childBody.gameObject.AddComponent<ConfigurableJoint>();
            joint.autoConfigureConnectedAnchor = false;
            joint.anchor = _anchorLocal[child];
            joint.connectedBody = parentBody;

            Vector3 worldAnchor = _parts[child].TransformPoint(_anchorLocal[child]);
            joint.connectedAnchor = parentBody.transform.InverseTransformPoint(worldAnchor);

            joint.xMotion = ConfigurableJointMotion.Locked;
            joint.yMotion = ConfigurableJointMotion.Locked;
            joint.zMotion = ConfigurableJointMotion.Locked;

            bool locked;
            _lockedAngular.TryGetValue(child, out locked);
            if (locked)
            {
                joint.angularXMotion = ConfigurableJointMotion.Locked;
                joint.angularYMotion = ConfigurableJointMotion.Locked;
                joint.angularZMotion = ConfigurableJointMotion.Locked;
            }
            else
            {
                joint.angularXMotion = ConfigurableJointMotion.Free;
                joint.angularYMotion = ConfigurableJointMotion.Free;
                joint.angularZMotion = ConfigurableJointMotion.Free;
            }

            joint.enableCollision = false;
            joint.breakForce = float.MaxValue;
            joint.breakTorque = float.MaxValue;
            _joints[child] = joint;
        }

        /// <summary>Controlled pose used while the subject is alive and standing.</summary>
        public void ApplyStandingPose(float time)
        {
            if (_ragdoll) return;
            float breath = Mathf.Sin(time * 1.7f) * 0.012f;
            float sway = Mathf.Sin(time * 0.8f) * 0.03f;

            foreach (KeyValuePair<LimbType, Vector3> pair in _basePosition)
            {
                Transform part = _parts[pair.Key];
                Vector3 position = pair.Value;
                Quaternion rotation = Quaternion.identity;

                switch (pair.Key)
                {
                    case LimbType.Head:
                        position += new Vector3(0f, breath * 0.5f, 0f);
                        rotation = Quaternion.Euler(0f, sway * 40f, 0f);
                        break;
                    case LimbType.Torso:
                        position += new Vector3(0f, breath, 0f);
                        rotation = Quaternion.Euler(breath * 2f, 0f, 0f);
                        break;
                    case LimbType.LeftUpperArm:
                        rotation = Quaternion.Euler(0f, 0f, -3f + sway * 6f);
                        break;
                    case LimbType.RightUpperArm:
                        rotation = Quaternion.Euler(0f, 0f, 3f - sway * 6f);
                        break;
                }

                part.localPosition = position;
                part.localRotation = rotation;
            }
        }

        /// <summary>Switch to physics driven body: the subject collapses and reacts to impacts.</summary>
        public void EnableRagdoll()
        {
            if (_ragdoll) return;
            _ragdoll = true;
            foreach (KeyValuePair<LimbType, Rigidbody> pair in _bodies)
            {
                Rigidbody body = pair.Value;
                body.isKinematic = false;
                body.useGravity = true;
                body.wakeUp();
            }
        }

        /// <summary>Cut the joint of a limb so the body part falls away.</summary>
        public void SeverLimb(LimbType limb)
        {
            ConfigurableJoint joint;
            if (_joints.TryGetValue(limb, out joint) && joint != null)
            {
                Object.Destroy(joint);
                _joints[limb] = null;
            }
            Rigidbody body = Body(limb);
            if (body != null)
            {
                body.isKinematic = false;
                body.wakeUp();
            }
        }

        public void ResetToStanding()
        {
            foreach (KeyValuePair<LimbType, ConfigurableJoint> pair in _joints)
            {
                if (pair.Value == null) continue;
                LimbType limb = pair.Key;
                LimbType parent;
                if (!_parents.TryGetValue(limb, out parent)) continue;
                Destroy(pair.Value);
                _joints[limb] = null;
                Connect(limb, parent);
            }

            _ragdoll = false;
            foreach (KeyValuePair<LimbType, Rigidbody> pair in _bodies)
            {
                pair.Value.isKinematic = true;
                pair.Value.velocity = Vector3.zero;
                pair.Value.angularVelocity = Vector3.zero;
            }
            ApplyStandingPose(0f);
        }
    }
}
