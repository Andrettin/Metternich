import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Universal
import "./dialogs"

Item {
	id: religion_view
	
	SmallText {
		id: religion_label
		text: "Religion"
		anchors.top: parent.top
		anchors.topMargin: 16 * scale_factor
		anchors.horizontalCenter: parent.horizontalCenter
	}
	
	CustomIconImage {
		id: religion_icon
		anchors.top: religion_label.bottom
		anchors.topMargin: 8 * scale_factor
		anchors.horizontalCenter: parent.horizontalCenter
		icon_identifier: domain_game_data.religion.icon.identifier
		name: domain_game_data.religion.name
	}
	
	DeityPortraitGridItem {
		id: major_deity_portrait
		anchors.top: religion_icon.bottom
		anchors.topMargin: 16 * scale_factor
		anchors.horizontalCenter: parent.horizontalCenter
		deity_slot: metternich.defines.major_deity_slot
	}
	
	Grid {
		id: deity_portrait_grid
		anchors.top: major_deity_portrait.bottom
		anchors.topMargin: 8 * scale_factor
		anchors.horizontalCenter: parent.horizontalCenter
		columns: 4
		spacing: 8 * scale_factor
		
		Repeater {
			model: metternich.get_deity_slots()
			
			DeityPortraitGridItem {
				deity_slot: model.modelData
				visible: deity_slot !== metternich.defines.major_deity_slot && domain_government.get_available_deities_qvariant_list(deity_slot).length > 0
			}
		}
	}
	
	DeityChoiceDialog {
		id: deity_choice_dialog
	}
}
