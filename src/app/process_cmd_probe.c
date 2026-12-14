#include "process_cmd_common.h"
#include "processor_struct.h"
#include "args.h"
#include "report.h"

#include "ddc/ci_dev.h"
#include "ddc/id/edid_base_parser.h"

void
process_cmd_probe(struct processor *proc)
{
  struct ddcci_dev     *dev = &proc->dev;
  struct reporter      *rp  =  proc->rp;
  struct reporter_tree *rp_tree;

  rp_tree = report_tree("/dev/i2c-%u", ddcci_dev_num(dev));
  if (!arg__verbose()) {
    report_consume_tree(rp, rp_tree, rp_default_tree_syntax());
  } else {
    struct reporter_node *rp_dev_info, *rp_edid, *rp_caps;

    process_cmd_ensure_caps(proc, false);

    if ((rp_dev_info = report_node(rp_tree, "Device Info"))) {
      ddc_type const type = ddcci_dev_type(dev);

      report_node(rp_dev_info, "DDC Type: %s", rp_ddc_type(type));
    }

    if ((rp_edid = report_node(rp_tree, "EDID Base Block Summary"))) {
      struct edid_base const *edid = ddcci_dev_edid_base(dev);

      report_node(rp_edid, "Manufacturer:  %s", edid_base_parse_manufacturer(edid).str);
      report_node(rp_edid, "Product Code:  %u", edid_base_parse_product_code(edid));
      report_node(rp_edid, "Serial Number: %u", edid_base_parse_serial_number(edid));
      report_node(rp_edid, "Date:          %s", edid_base_parse_manufacture_date(edid).str);
      report_node(rp_edid, "Version:       %s", edid_base_parse_version(edid).str);
    }

    if ((rp_caps = report_node(rp_tree, "DDC/CI Capabilities Summary"))) {
      struct ddcci_caps_identified identified;
      ddcci_dev_caps_get_identified(dev, &identified);

      if (identified.prot)
        report_node(rp_caps, "Protocol Class:   %.*s", sv_pr_arg(identified.prot));
      if (identified.type)
        report_node(rp_caps, "Display Type:     %.*s", sv_pr_arg(identified.type));
      if (identified.model)
        report_node(rp_caps, "Display Model:    %.*s", sv_pr_arg(identified.model));
      if (identified.mccs_ver)
        report_node(rp_caps, "MCCS Version:     %.*s", sv_pr_arg(identified.mccs_ver));
      if (identified.cmds)
        report_node(rp_caps, "Monitor Commands: ...");
      if (identified.vcp)
        report_node(rp_caps, "VCP Operations:   ...");
    }

    report_consume_tree(rp, rp_tree, rp_verbose_tree_syntax());
  }
}
