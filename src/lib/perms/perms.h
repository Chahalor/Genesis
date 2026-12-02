// Header

# pragma once

/* ************************************************************************** */
/*                                 Headers                                    */
/* ************************************************************************** */

/* -----| Systems   |----- */
	//...

/* -----| Globals   |----- */
# include "lib_config.h"
# include "lib_standards.h"

/* -----| Internals |----- */
# include "types.h"

/* -----| Modules   |----- */
	//...

/* ************************************************************************** */
/*                                 Macros                                     */
/* ************************************************************************** */
	//...

/* ************************************************************************** */
/*                                 Prototypes                                 */
/* ************************************************************************** */

RBAC	*rbac_create(void);
void	rbac_destroy(RBAC	*rbac);

perm_id_t rbac_permission_create(
	RBAC *rbac,
	const char *name
);

bool rbac_permission_remove(
	RBAC *rbac,
	perm_id_t permission
);

role_id_t rbac_role_create(
	RBAC *rbac,
	const char *name
);

bool rbac_role_remove(
	RBAC *rbac,
	role_id_t role
);

bool rbac_role_grant(
	RBAC *rbac,
	role_id_t role,
	perm_id_t permission
);

bool rbac_role_revoke(
	RBAC *rbac,
	role_id_t role,
	perm_id_t permission
);

bool rbac_role_has(
	const RBAC *rbac,
	role_id_t role,
	perm_id_t permission
);