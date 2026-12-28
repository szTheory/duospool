// SPDX-License-Identifier: Apache-2.0
// SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
import candidate from "./candidate.mjs";
import { facade } from "./facade.mjs";
export default async options => facade(await candidate(options));
