#include "APIHelper.h"

#include <stdlib.h>
#include <string.h>

namespace jni
{

Class::Class(const char* name, jclass clazz) : m_Class(clazz ? static_cast<jclass>(jni::NewGlobalRef(clazz)) : 0)
{
	m_ClassName = static_cast<char *>(malloc(strlen(name) + 1));
	strcpy(m_ClassName, name);
}

Class::~Class()
{
	jclass clazz = m_Class.exchange(0, std::memory_order_acq_rel);
	if (clazz)
		jni::DeleteGlobalRef(clazz);
	free(m_ClassName);
}

// Several threads can get here at once on first use. Each one creates its own global ref and only the first one is kept.
// The others delete their own ref, which no other thread has seen, and return the kept one.
jclass Class::Resolve()
{
	jclass found = jni::FindClass(m_ClassName);
	if (!found)
		return 0;

	jclass created = static_cast<jclass>(jni::NewGlobalRef(found));
	jni::DeleteLocalRef(found);
	if (!created)
		return 0;

	jclass expected = 0;
	if (m_Class.compare_exchange_strong(expected, created, std::memory_order_acq_rel, std::memory_order_acquire))
		return created;

	jni::DeleteGlobalRef(created);
	return expected;
}


}
