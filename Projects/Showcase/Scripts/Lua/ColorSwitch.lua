-- ColorSwitch.lua: a switch that turns the light named in `target` on and off. The switch itself changes material
-- (`onMaterial` / `offMaterial`, a material's GUID) so you can see its state. The Light Court has one for each lamp.
local Script = {
    properties = {
        target = "",
        onMaterial = "",
        offMaterial = "",
        sound = "",
    },
}

function Script:onStart()
    self.light = rm.scene.find(self.properties.target)
    self.isOn = self.light ~= nil and self.light.active
end

function Script:onInteract(interactor)
    if self.light == nil then
        return
    end
    self.isOn = not self.isOn
    self.light.active = self.isOn
    local material = self.isOn and self.properties.onMaterial or self.properties.offMaterial
    if material ~= "" then
        self.gameObject:setProperty("MeshRenderer", "material", material)
    end
    if self.properties.sound ~= "" then
        rm.audio.playOneShot(self.properties.sound, self.gameObject:getTransform():worldPosition(), 0.8)
    end
end

return Script
