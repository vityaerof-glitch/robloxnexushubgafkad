using UnityEngine;

namespace ProjectCarl.Game
{
    /// <summary>
    /// Hostile CARL behaviour used in survival mode: armed subjects shoot from a
    /// distance, zombies shamble in and use their limbs.
    /// </summary>
    public class CarlAI : MonoBehaviour
    {
        public CarlSubject Subject;
        public bool Zombie;
        public float MoveSpeed = 2.1f;
        public float AttackRange = 1.5f;
        public float AttackDamage = 15f;
        public float FireInterval = 1.5f;

        private float _timer;
        private float _accuracy = 0.75f;

        public void Build(CarlSubject subject, bool zombie)
        {
            Subject = subject;
            Zombie = zombie;
            MoveSpeed = zombie ? 1.7f : 1.2f;
            AttackRange = zombie ? 1.5f : 9f;
            AttackDamage = zombie ? 17f : 11f;
            FireInterval = zombie ? 1.1f : 1.6f;
            _accuracy = zombie ? 0.4f : 0.7f;
        }

        private void Update()
        {
            if (Subject == null || Subject.Sim.Dead) return;
            if (GameManager.Instance == null || GameManager.Instance.Player == null) return;

            PlayerInteractor player = GameManager.Instance.Player;
            if (player.IsDead) return;

            Vector3 target = player.transform.position;
            Vector3 toTarget = target - transform.position;
            toTarget.y = 0f;
            float distance = toTarget.magnitude;

            if (distance > 0.05f)
            {
                transform.rotation = Quaternion.LookRotation(toTarget.normalized, Vector3.up);
            }

            if (distance > AttackRange)
            {
                transform.position += toTarget.normalized * MoveSpeed * Time.deltaTime;
            }
            else if (Zombie)
            {
                _timer -= Time.deltaTime;
                if (_timer <= 0f)
                {
                    _timer = FireInterval;
                    player.TakeDamage(AttackDamage, "zombie CARL");
                    BloodFx.Spray(player.transform.position + Vector3.up, Vector3.up, 0.4f);
                }
            }

            if (!Zombie)
            {
                _timer -= Time.deltaTime;
                if (_timer <= 0f && distance < AttackRange * 1.6f)
                {
                    _timer = FireInterval;
                    ShootAt(player);
                }
            }
        }

        private void ShootAt(PlayerInteractor player)
        {
            Camera cam = player.Eye;
            Vector3 origin = transform.position + Vector3.up * 1.4f;
            Vector3 direction = (cam.transform.position - origin).normalized;
            direction += new Vector3(Random.Range(-1f, 1f), Random.Range(-1f, 1f), Random.Range(-1f, 1f)) * (1f - _accuracy) * 0.35f;
            direction.Normalize();

            RaycastHit hit;
            if (Physics.Raycast(origin, direction, out hit, 60f))
            {
                if (hit.collider.GetComponentInParent<PlayerInteractor>() != null)
                {
                    player.TakeDamage(AttackDamage, "armed CARL");
                }
                else
                {
                    MaterialFactory.SpawnImpact(hit.point, hit.normal);
                }
            }
        }
    }
}
