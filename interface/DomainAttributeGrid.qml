import QtQuick
import QtQuick.Controls

Grid {
	id: domain_attribute_grid
	columns: 6
	columnSpacing: 8 * scale_factor
	rowSpacing: 8 * scale_factor
	verticalItemAlignment: Grid.AlignVCenter
	
	property var domain: null
	
	Repeater {
		model: domain && domain.game_data ? metternich.get_domain_attributes() : []
		
		StatItem {
			name: attribute ? format_text(attribute.name + (modifier_string.length > 0 ? ("\t\t" + modifier_string) : "")) : ""
			icon_identifier: attribute ? attribute.tiny_icon.identifier : ""
			text: number_string(attribute_value)
			
			readonly property var attribute: model.modelData
			readonly property int attribute_value: attribute && domain ? domain.game_data.get_attribute_value_int(attribute) : 0
			readonly property string modifier_string: attribute && domain ? domain.game_data.get_attribute_modifier_string(attribute) : ""
		}
	}
	
	StatItem {
		name: "Consumption"
		icon_identifier: "dungeon"
		text: domain && domain.game_data ? number_string(domain.game_data.consumption) : ""
		visible: domain && domain.game_data && domain.game_data.consumption > 0
	}
	
	StatItem {
		name: "Unrest"
		icon_identifier: "war"
		text: domain && domain.game_data ? number_string(domain.game_data.unrest) : ""
		visible: domain && domain.game_data && domain.game_data.unrest > 0
	}
}
