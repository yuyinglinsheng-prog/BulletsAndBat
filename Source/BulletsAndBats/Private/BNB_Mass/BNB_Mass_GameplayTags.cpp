// BNB Mass Entity — Native GameplayTags Definition


#include "BNB_Mass/BNB_Mass_GameplayTags.h"

namespace BNB_Mass_GameplayTags
{
	UE_DEFINE_GAMEPLAY_TAG(MetaType_Enemy, "MetaType.Enemy");
	UE_DEFINE_GAMEPLAY_TAG(MetaType_Projectile, "MetaType.Projectile");
	UE_DEFINE_GAMEPLAY_TAG(MetaType_Pickup, "MetaType.Pickup");
	UE_DEFINE_GAMEPLAY_TAG(MetaType_Effect, "MetaType.Effect");
	UE_DEFINE_GAMEPLAY_TAG(MetaType_Player, "MetaType.Player");

	// Enemy 子类型
	UE_DEFINE_GAMEPLAY_TAG(MetaType_Enemy_Runner,  "MetaType.Enemy.Runner");
	UE_DEFINE_GAMEPLAY_TAG(MetaType_Enemy_Tank,    "MetaType.Enemy.Tank");
	UE_DEFINE_GAMEPLAY_TAG(MetaType_Enemy_Swarmer, "MetaType.Enemy.Swarmer");
	UE_DEFINE_GAMEPLAY_TAG(MetaType_Enemy_Archer,  "MetaType.Enemy.Archer");
	UE_DEFINE_GAMEPLAY_TAG(MetaType_Enemy_Elite,   "MetaType.Enemy.Elite");
}
