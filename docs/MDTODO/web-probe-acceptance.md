# HWLAB v0.3 MDTODO Web Probe Acceptance

## R1 Project management navigation [Processing]

Acceptance fixture for HWLAB #2166. This file is intentionally stored in the D601 HWPOD workspace so Web Project Management can read and write it through the HWPOD source adapter.

### R1.1 P6 web-probe edited task [completed]

P6 body updated through web-probe command on D601 HWPOD workspace.

#### R1.1.1 P6 web-probe child task

Created by web-probe command acceptance.

### R1.3 P6 web-probe sibling task

Created by continue command acceptance.

### R1.2 Workbench launch anchor

This task is used to launch Workbench from the MDTODO page through a public API association rather than component containment.

## R2 Source adapter checks

The Project Management service should discover this file from `docs/MDTODO/`, parse Rxx headings, and persist mutations back through `workspace.write`.
