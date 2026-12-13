#ifndef _EOKAS_SEMA_SATISFACTION_H_
#define _EOKAS_SEMA_SATISFACTION_H_

#include "SemaType.h"

namespace eokas
{
    /**
     * Spec: 遵循 (Satisfies) / 约束 (Constrains).
     * `type` satisfies `schema` iff the candidate (child schema, struct, or
     * builtin) fulfills schema S. This is the sole public Satisfies predicate.
     */
    class SemaSatisfaction
    {
    public:
        // 类型 type 遵循契约 schema。
        static bool satisfies(SemaType* type, SemaTypeSchema* schema);

        static const SemaTypeSchema::Method* findEffective(SemaTypeSchema* s, const String& name);
    };
}

#endif //_EOKAS_SEMA_SATISFACTION_H_
