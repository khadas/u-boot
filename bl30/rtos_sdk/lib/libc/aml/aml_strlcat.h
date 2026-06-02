/*
 * libs/libc/string/lib_strlcat.c
 *
 * Licensed to the Apache Software Foundation (ASF) under one or more
 * contributor license agreements.  See the NOTICE file distributed with
 * this work for additional information regarding copyright ownership.  The
 * ASF licenses this file to you under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the
 * License.  You may obtain a copy of the License at
 *
 *   http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.  See the
 * License for the specific language governing permissions and limitations
 * under the License.
 *
 */

#ifndef __AML_STRNCAT_H__
#define __AML_STRNCAT_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>

#ifndef FAR
#define FAR
#endif

size_t strlcat(FAR char *dst, FAR const char *src, size_t dsize);

#ifdef __cplusplus
}
#endif

#endif
