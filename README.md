Magma is a learning project to create a video games engine focused on a Vulkan renderer.

Next granular tasks:

- assets loading with Assimp

- implement basic litghing where a light is an EC component
- refactoring: put everything under a namespace

Future broad tasks:
- skinned meshes
- shadow maps
- cascaded shadow maps
- deferred rendering
- better inclusion of SDL in CMake

Done:
- implement proper loading of gltf meshes with a component
- refactoring: convert all the class _members to m_members
- go through all the rendering code and refactor along the way
- continue the implementation of the GLTF loader until it loads Ponza decently

