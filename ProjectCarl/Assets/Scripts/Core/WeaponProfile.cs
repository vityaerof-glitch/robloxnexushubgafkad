namespace ProjectCarl.Core
{
    /// <summary>
    /// Static description of a tool. The Unity side turns this into a real weapon
    /// component, but the same numbers drive the headless damage simulation.
    /// </summary>
    public sealed class WeaponProfile
    {
        public string Id = "pistol9";
        public string DisplayName = "9mm Service Pistol";
        public string Category = "Firearm";

        /// <summary>Damage energy delivered by a single projectile.</summary>
        public float Energy = 45f;

        /// <summary>Millimetres of tissue the projectile can chew through.</summary>
        public float PenetrationMm = 24f;

        public int Pellets = 1;
        public float SpreadDegrees = 1.4f;
        public float RoundsPerMinute = 380f;
        public int MagazineSize = 15;
        public float ReloadSeconds = 1.5f;

        /// <summary>Blade tools cut instead of shooting.</summary>
        public bool IsBlade = false;

        /// <summary>Millimetres of tissue removed per second while the blade is inside the body.</summary>
        public float BladeCutMmPerSecond = 14f;

        /// <summary>Ignition / healing style tools (incinerator, defibrillator).</summary>
        public bool IsThermal = false;
        public float ThermalPower = 0f;

        public static WeaponProfile[] DefaultLoadout()
        {
            return new[]
            {
                new WeaponProfile
                {
                    Id = "pistol9", DisplayName = "9mm Service Pistol", Category = "Firearm",
                    Energy = 42f, PenetrationMm = 22f, SpreadDegrees = 1.4f,
                    RoundsPerMinute = 360f, MagazineSize = 15, ReloadSeconds = 1.5f
                },
                new WeaponProfile
                {
                    Id = "shotgun12", DisplayName = "12ga Pump Shotgun", Category = "Firearm",
                    Energy = 26f, PenetrationMm = 11f, Pellets = 9, SpreadDegrees = 5.5f,
                    RoundsPerMinute = 75f, MagazineSize = 6, ReloadSeconds = 2.6f
                },
                new WeaponProfile
                {
                    Id = "ak47", DisplayName = "AK-47", Category = "Firearm",
                    Energy = 58f, PenetrationMm = 34f, SpreadDegrees = 2.2f,
                    RoundsPerMinute = 600f, MagazineSize = 30, ReloadSeconds = 2.3f
                },
                new WeaponProfile
                {
                    Id = "rifle308", DisplayName = ".308 Bolt Rifle", Category = "Firearm",
                    Energy = 120f, PenetrationMm = 62f, SpreadDegrees = 0.4f,
                    RoundsPerMinute = 48f, MagazineSize = 5, ReloadSeconds = 3.0f
                },
                new WeaponProfile
                {
                    Id = "blade", DisplayName = "Scalpel / Blade", Category = "Melee",
                    Energy = 18f, PenetrationMm = 0f, IsBlade = true,
                    RoundsPerMinute = 120f, MagazineSize = 0, ReloadSeconds = 0f,
                    BladeCutMmPerSecond = 26f
                },
                new WeaponProfile
                {
                    Id = "physicsgun", DisplayName = "Physics Manipulator", Category = "Tool",
                    Energy = 0f, PenetrationMm = 0f, RoundsPerMinute = 60f
                }
            };
        }
    }
}
