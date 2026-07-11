#pragma once
#include "EngineException.h"


#define BROKEN_INVARIANT(msg) throw CEngineException(std::string("Broken invariant: ") + (msg));
#define CHECK(cond) if (!(cond)) throw CEngineException("Check failed: " #cond);
#define CHECK_MSG(cond, msg) if (!(cond)) throw CEngineException("Check failed: " #cond " | " msg);
#define NOT_IMPLEMENTED() throw CEngineException("Not implemented: " + std::string(__FUNCTION__));