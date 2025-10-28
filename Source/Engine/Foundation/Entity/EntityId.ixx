export module Engine.Foundation.Entity:EntityId;
import Engine.Foundation.CoreTypes;

export using EntityId = int32;

export constexpr EntityId c_invalidEntityId = -1;
export constexpr EntityId c_startIdGeneration = 1000;
export constexpr EntityId c_rootNodeId = 10;

