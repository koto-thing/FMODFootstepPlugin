// FMOD Studio deck UI for the Footstep generator.
// This file is copied next to the plug-in DLL by the Visual Studio project.

(function () {
    var widget = studio.ui.deckWidgetType;
    var layout = studio.ui.layoutType;

    function label(text) {
        return {
            deckWidgetType: widget.Label,
            text: text,
            alignment: studio.ui.alignment.AlignHCenter,
        };
    }

    function dial(binding, color) {
        return {
            deckWidgetType: widget.Dial,
            binding: binding,
            color: color,
            minimumWidth: 54,
        };
    }

    function dropdown(binding, width) {
        return {
            deckWidgetType: widget.Dropdown,
            binding: binding,
            minimumWidth: width || 76,
        };
    }

    function framedColumn(title, items, margins) {
        return {
            deckWidgetType: widget.Layout,
            layout: layout.VBoxLayout,
            isFramed: true,
            spacing: 4,
            contentsMargins: margins || { left: 8, top: 4, right: 8, bottom: 5 },
            items: [label(title)].concat(items),
        };
    }

    studio.plugins.registerPluginDescription("Footstep", {
        companyName: "Pandd",
        productName: "Footstep",

        parameters: {
            "Walk": { displayName: "Continuous" },
            "Pace": { displayName: "Pace" },
            "Weight": { displayName: "Weight" },
            "Shoe Type": {
                displayName: "Shoe",
                enumeration: ["Hard", "Soft", "Barefoot"],
            },
            "Pan Enable": { displayName: "Stereo Pan" },
            "Pan Width": { displayName: "Width" },
            "Volume": { displayName: "Output" },
            "Trigger Step": { displayName: "One Shot" },
            "Gait": {
                displayName: "Gait",
                enumeration: ["Walk", "Run", "Jump"],
            },
            "Foot Length": { displayName: "Foot Length" },
            "Surface": {
                displayName: "Surface",
                enumeration: ["Concrete", "Wood", "Metal", "Wet Gravel"],
            },
            "Seed": { displayName: "Seed" },
            "Variation": { displayName: "Variation" },
            "Scuff Chance": { displayName: "Scuff" },
            "Shoe Detail": { displayName: "Detail" },
            "Auto Gait": { displayName: "Auto Gait" },
        },

        defaultConfigurations: [
            {
                name: "Natural Walk / Concrete",
                parameterValues: {
                    "Walk": true,
                    "Auto Gait": true,
                    "Pace": 0.5,
                    "Weight": 0.5,
                    "Gait": 0,
                    "Shoe Type": 0,
                    "Surface": 0,
                    "Foot Length": 0.5,
                    "Variation": 0.65,
                    "Scuff Chance": 0.08,
                    "Shoe Detail": 0.7,
                    "Pan Enable": false,
                    "Volume": 0.0,
                },
            },
            {
                name: "Fast Run / Metal",
                parameterValues: {
                    "Walk": true,
                    "Auto Gait": true,
                    "Pace": 1.65,
                    "Weight": 0.65,
                    "Shoe Type": 0,
                    "Surface": 2,
                    "Variation": 0.55,
                    "Scuff Chance": 0.04,
                    "Shoe Detail": 0.85,
                    "Pan Enable": false,
                    "Volume": -3.0,
                },
            },
            {
                name: "Barefoot / Wood",
                parameterValues: {
                    "Walk": true,
                    "Auto Gait": true,
                    "Pace": 0.35,
                    "Weight": 0.4,
                    "Shoe Type": 2,
                    "Surface": 1,
                    "Variation": 0.75,
                    "Scuff Chance": 0.12,
                    "Shoe Detail": 0.8,
                    "Pan Enable": false,
                    "Volume": 0.0,
                },
            },
            {
                name: "Wet Gravel Road",
                parameterValues: {
                    "Walk": true,
                    "Auto Gait": true,
                    "Pace": 0.45,
                    "Weight": 0.55,
                    "Shoe Type": 0,
                    "Surface": 3,
                    "Foot Length": 0.58,
                    "Variation": 0.82,
                    "Scuff Chance": 0.42,
                    "Shoe Detail": 0.9,
                    "Pan Enable": false,
                    "Volume": -1.5,
                },
            },
        ],

        deckUi: {
            deckWidgetType: widget.Layout,
            layout: layout.HBoxLayout,
            spacing: 8,
            contentsMargins: { left: 7, top: 4, right: 7, bottom: 4 },
            items: [
                framedColumn("FOOTSTEP", [
                    {
                        deckWidgetType: widget.Layout,
                        layout: layout.HBoxLayout,
                        spacing: 4,
                        items: [
                            {
                                deckWidgetType: widget.Button,
                                binding: "Walk",
                                text: "WALK",
                                buttonWidth: 52,
                            },
                            {
                                deckWidgetType: widget.Button,
                                binding: "Trigger Step",
                                text: "STEP",
                                buttonWidth: 52,
                            },
                        ],
                    },
                    {
                        deckWidgetType: widget.Button,
                        binding: "Auto Gait",
                        text: "AUTO GAIT",
                        buttonWidth: 108,
                    },
                ]),

                framedColumn("MOVEMENT", [
                    dropdown("Gait", 76),
                    {
                        deckWidgetType: widget.Layout,
                        layout: layout.HBoxLayout,
                        spacing: 4,
                        items: [
                            dial("Pace", "#57B8FF"),
                            dial("Weight", "#57B8FF"),
                            dial("Foot Length", "#57B8FF"),
                        ],
                    },
                ]),

                framedColumn("CONTACT", [
                    {
                        deckWidgetType: widget.Layout,
                        layout: layout.HBoxLayout,
                        spacing: 5,
                        items: [
                            dropdown("Shoe Type", 76),
                            dropdown("Surface", 92),
                        ],
                    },
                    {
                        deckWidgetType: widget.Layout,
                        layout: layout.HBoxLayout,
                        spacing: 4,
                        items: [
                            dial("Shoe Detail", "#E9A84A"),
                            dial("Scuff Chance", "#E9A84A"),
                        ],
                    },
                ]),

                framedColumn("HUMANIZE", [
                    {
                        deckWidgetType: widget.Layout,
                        layout: layout.HBoxLayout,
                        spacing: 4,
                        items: [
                            dial("Variation", "#A67CFF"),
                            {
                                deckWidgetType: widget.NumberBox,
                                binding: "Seed",
                                color: "#45356B",
                                minimumWidth: 68,
                            },
                        ],
                    },
                ]),

                framedColumn("OUTPUT", [
                    {
                        deckWidgetType: widget.Button,
                        binding: "Pan Enable",
                        text: "STEREO PAN",
                        buttonWidth: 82,
                    },
                    {
                        deckWidgetType: widget.Layout,
                        layout: layout.HBoxLayout,
                        spacing: 4,
                        items: [
                            dial("Pan Width", "#6FD39A"),
                            dial("Volume", "#6FD39A"),
                        ],
                    },
                ]),
            ],
        },
    });
}());
